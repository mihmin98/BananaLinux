#!/bin/sh
# The check of the player's Game Boy Pokémon ROMs (kiwami/tests/gbpk-roms.sh) on made-up folders: none is skipped; an
# empty one fails naming the six required files; a file with a listed name and other bytes is a wrong file, and six of
# them can't pass; and, with a made-up list, a file found by its SHA-1 under its name or another, an optional one
# missing, an unlisted file named, the GBA folder's files looked for without failing the check; a listed file in a
# subfolder found by its path, one two levels down not looked at, and a patch (.bps) beside it not named. Run by
# kiwami/tests/ci.sh, or by hand:
#   kiwami/tests/gbpk-roms-madeup.sh
set -e
cd "$(dirname "$0")/../.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
export GBPK_ROMS_OUT=$T/pictures
rr() { GB_ROMS=$T/$1 GBA_ROMS=$T/${2:-none} NDS_ROMS=$T/none kiwami/tests/gbpk-roms.sh > "$T/out" 2>&1; }
has() { grep -qxF -- "gbpk-roms: $1" "$T/out" || { echo "gbpk-roms: no line '$1' in: $(cat "$T/out")" >&2; exit 1; }; }
rr none || { echo "gbpk-roms: failed with no folder" >&2; exit 1; }
has "skipped, no ROMs in $T/none (GB_ROMS)"
mkdir "$T/empty" "$T/six" "$T/ok" "$T/gba"
! rr empty || { echo "gbpk-roms: an empty folder passed" >&2; exit 1; }
awk '!/^#/ && $2 == "gb" && $3 == "required" { n = $0; for (i = 1; i <= 4; i++) sub(/^[^ ]+ +/, "", n); print n }' \
    kiwami/tests/gbpk/roms.sha1 > "$T/required"
[ "$(wc -l < "$T/required")" = 6 ] || { echo "gbpk-roms: roms.sha1 hasn't six required files" >&2; exit 1; }
while IFS= read -r n; do has "$n: missing"; done < "$T/required"
has "0 of 6 required files ok in $T/empty"
has "no folder $T/none (GBA_ROMS): its 11 files not looked for"
has "no folder $T/none (NDS_ROMS): its 7 files not looked for"
while IFS= read -r n; do echo "$n" > "$T/six/$n"; done < "$T/required"
! rr six || { echo "gbpk-roms: six made-up files passed" >&2; exit 1; }
while IFS= read -r n; do has "$n: wrong file: sha1 $(echo "$n" | sha1sum | cut -c1-40)"; done < "$T/required"
printf a > "$T/ok/Made Up (USA).gb"; printf b > "$T/ok/b.GBC"; printf c > "$T/ok/c.gbc"; printf d > "$T/ok/readme.txt"
mkdir -p "$T/ok/romhacks/deeper"; printf g > "$T/ok/romhacks/g.gbc"; printf i > "$T/ok/romhacks/g.bps"; printf j > "$T/ok/romhacks/deeper/j.gb"
printf e > "$T/gba/e.gba"; printf f > "$T/gba/Made Up GBA (USA).gba"
h() { printf "$1" | sha1sum | cut -c1-40; }
{ echo '# made up'
  echo "$(h a) gb required made Made Up (USA).gb"
  echo "$(h b) gb required made Made Up (Europe).gbc"
  echo "$(h z) gb optional made Made Up (Japan).gbc"
  echo "$(h g) gb optional made Made Up Hack (v1).gbc"
  echo "$(h j) gb optional made Made Up Deeper.gb"
  echo "$(h e) gba optional made Made Up Advance (USA).gba"
  echo "$(h z) gba optional made Made Up GBA (USA).gba"; } > "$T/list"
GBPK_ROMS_LIST=$T/list rr ok gba || { echo "gbpk-roms: the made-up list's files failed: $(cat "$T/out")" >&2; exit 1; }
has "Made Up (USA).gb: ok"
has "Made Up (Europe).gbc: ok (named b.GBC)"
has "Made Up (Japan).gbc: missing"
has "Made Up Hack (v1).gbc: ok (named romhacks/g.gbc)"
has "Made Up Deeper.gb: missing"
! grep -qE 'g\.bps|deeper' "$T/out" || { echo "gbpk-roms: named a patch or a file two folders down: $(cat "$T/out")" >&2; exit 1; }
has "not listed, left alone: c.gbc (sha1 $(h c))"
has "2 of 2 required files ok in $T/ok"
has "Made Up Advance (USA).gba: ok (named e.gba)"
has "Made Up GBA (USA).gba: wrong file: sha1 $(h f)"
! grep -q 'readme' "$T/out" || { echo "gbpk-roms: looked at readme.txt" >&2; exit 1; }
# a ROM hack (the list's .patches) against its retail ROM: changed only inside its ranges passes; changed outside them,
# another size, or no retail ROM to compare with fails
mkdir "$T/hack"
mk() { python3 -I -c 'import sys; b = bytearray(256); [b.__setitem__(int(o, 16), 0xFF) for o in sys.argv[2:]]; open(sys.argv[1], "wb").write(b)' "$@"; }
mk "$T/hack/retail.gb"; mk "$T/hack/fast.gb" 10 11 1f 80; mk "$T/hack/bad.gb" 10 20; head -c 255 "$T/hack/retail.gb" > "$T/hack/short.gb"
f() { sha1sum < "$T/hack/$1" | cut -c1-40; }
# hk <hack file>: the list with retail.gb and that file, and that file as a hack of retail.gb, then run
hk() {
    { echo "$(f retail.gb) gb required made Retail.gb"; echo "$(f $1) gb optional made Fast.gb"; } > "$T/hack.sha1"
    echo "$(f $1) $(f retail.gb) 0010-0020 0080-0081" > "$T/hack.patches"
    GBPK_ROMS_LIST=$T/hack.sha1 rr hack
}
hk fast.gb || { echo "gbpk-roms: a hack inside its patch failed: $(cat "$T/out")" >&2; exit 1; }
has "fast.gb: differs from retail.gb only in its patch (4 bytes in 0010-0020 0080-0081)"
! hk bad.gb || { echo "gbpk-roms: a hack changed outside its patch passed" >&2; exit 1; }
has "bad.gb: differs from retail.gb outside its patch, first at 0x0020"
! hk short.gb || { echo "gbpk-roms: a hack of another size passed" >&2; exit 1; }
has "short.gb: not the size of retail.gb"
mv "$T/hack/retail.gb" "$T/retail.gb"
! GBPK_ROMS_LIST=$T/hack.sha1 rr hack || { echo "gbpk-roms: a hack with no retail ROM passed" >&2; exit 1; }
has "short.gb: no ROM with sha1 $(sha1sum < "$T/retail.gb" | cut -c1-40) to compare it with"
echo "gbpk-roms: checked on made-up folders"
