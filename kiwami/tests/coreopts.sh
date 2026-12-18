#!/bin/sh
# The fork's cores in upstream's ra-coreopts (kiwami/rootfs/usr/libexec/kiwami/coreopts), run through a copy of
# ra-coreopts whose card (/data), image settings (/etc/banana) and the fork's file point into a made-up folder:
# - SameBoy on the Game Boy: Grey, Green and Pocket become its mono palette, Game Boy Color and Super Game Boy leave it
#   to the emulator (a line Banana wrote taken out), no row back to the emulator's own, one changed in RetroArch's menu
#   since kept; the game's own palette before the system's; its colour correction not touched for the Game Boy;
# - SameBoy on the Game Boy Color: Colour correction On and Off, its palette not touched;
# - a new options file takes SameBoy's lines from RetroArch's shared one, and no other core's;
# - Gambatte still written by upstream's arm; without the fork's file, SameBoy left alone;
# - ra-coreopts' hook: the arm once, inside its "case $c in".
# Run by kiwami/tests/ci.sh:
#   kiwami/tests/coreopts.sh
set -e
cd "$(dirname "$0")/../.."
H=$PWD/kiwami/rootfs/usr/libexec/kiwami/coreopts
U=$PWD/system/rootfs/usr/libexec/banana/ra-coreopts
X=$(mktemp -d "${TMPDIR:-/tmp}/kiwami-coreopts.XXXXXX")
n=0
fail() { echo "coreopts: FAIL: $*" >&2; [ -d "$X" ] && find "$X/data" -type f 2>/dev/null | sed 's/^/  file: /' >&2; exit 1; }
ok() { n=$((n + 1)); }
O=$X/data/retroarch/config/SameBoy/SameBoy.opt
S=$X/data/banana/settings.conf
# the copy of ra-coreopts, its paths moved into $X (with the fork's file, or one that isn't there)
sed -e "s#/data/#$X/data/#g" -e "s#/etc/banana/#$X/etc/#g" -e "s#/usr/libexec/kiwami/coreopts#$H#g" "$U" > "$X/ra-coreopts"
sed -e "s#/data/#$X/data/#g" -e "s#/etc/banana/#$X/etc/#g" -e "s#/usr/libexec/kiwami/coreopts#$X/none#g" "$U" > "$X/ra-coreopts-nofork"
fresh() { rm -rf "${X:?}/data" "${X:?}/etc"; mkdir -p "$X/data/banana" "$X/data/retroarch" "$X/etc"; : > "$S"; }
# run <system> <core> [<ROM>]: ra-coreopts, its stderr in $X/err
run() { sh "$X/ra-coreopts" "$1" "/usr/lib/libretro/$2_libretro.so" ${3:+"$3"} 2> "$X/err" || fail "$*: exited $?"; }
# val <key>: its value in SameBoy's options file
val() { sed -n "s/^$1 = \"\(.*\)\"\$/\1/p" "$O" 2>/dev/null; }

# the hook: one arm, between "case $c in" and its esac
[ "$(grep -c '^sameboy) .*/usr/libexec/kiwami/coreopts.*# kiwami:' "$U")" = 1 ] || fail "ra-coreopts: the hook's arm isn't there once"; ok
awk '/^case \$c in$/ { c = 1 } c && /^sameboy\)/ { s = 1 } c && /^esac$/ { exit !s } END { if (!s) exit 1 }' "$U" ||
    fail "ra-coreopts: the hook's arm isn't inside its case \$c in"; ok

# the Game Boy's palette
for p in grey:greyscale green:lime pocket:olive; do
    fresh; echo "ra_gb_palette.gb = ${p%:*}" > "$S"; run gb sameboy
    [ "$(val sameboy_mono_palette)" = "${p#*:}" ] || fail "gb ${p%:*}: sameboy_mono_palette is '$(val sameboy_mono_palette)'"; ok
    [ -z "$(val sameboy_color_correction_mode)" ] || fail "gb ${p%:*}: colour correction written for the Game Boy"; ok
    grep -qx "ra-coreopts: gb: sameboy_mono_palette = ${p#*:}" "$X/err" || fail "gb ${p%:*}: logged '$(cat "$X/err")'"; ok
done
# again: nothing changes, nothing logged
cp "$O" "$X/once"; run gb sameboy
cmp -s "$O" "$X/once" || fail "a second run changed the file"; ok
[ ! -s "$X/err" ] || fail "a second run logged '$(cat "$X/err")'"; ok
# Game Boy Color and Super Game Boy: the emulator's own, Banana's line taken out
for p in gbc sgb; do
    fresh; echo "ra_gb_palette.gb = green" > "$S"; run gb sameboy
    echo "ra_gb_palette.gb = $p" > "$S"; run gb sameboy
    [ -z "$(val sameboy_mono_palette)" ] || fail "gb $p: sameboy_mono_palette left as '$(val sameboy_mono_palette)'"; ok
    grep -qx "ra-coreopts: gb: sameboy_mono_palette back to the emulator's own" "$X/err" || fail "gb $p: logged '$(cat "$X/err")'"; ok
done
# back to the emulator's own (no line), after one changed in RetroArch's menu: that one kept
fresh; echo "ra_gb_palette.gb = green" > "$S"; run gb sameboy
sed -i 's/^sameboy_mono_palette = .*/sameboy_mono_palette = "teal"/' "$O"
: > "$S"; run gb sameboy
[ "$(val sameboy_mono_palette)" = teal ] || fail "RetroArch's own choice became '$(val sameboy_mono_palette)'"; ok
# the game's own palette before the system's
fresh; echo "ra_gb_palette.gb = green" > "$S"; echo "gb/Tetris (World).gb = pocket" > "$X/data/banana/ra-per-game-gb_palette.conf"
run gb sameboy "/data/roms/gb/Tetris (World).gb"
[ "$(val sameboy_mono_palette)" = olive ] || fail "the game's own: '$(val sameboy_mono_palette)'"; ok
run gb sameboy "/data/roms/gb/Other.gb"
[ "$(val sameboy_mono_palette)" = lime ] || fail "another game: '$(val sameboy_mono_palette)'"; ok

# the Game Boy Color's colour correction
for p in on:"emulate hardware" off:off; do
    fresh; printf 'ra_colour.gbc = %s\nra_gb_palette.gb = green\n' "${p%%:*}" > "$S"; run gbc sameboy
    [ "$(val sameboy_color_correction_mode)" = "${p#*:}" ] || fail "gbc ${p%%:*}: '$(val sameboy_color_correction_mode)'"; ok
    [ -z "$(val sameboy_mono_palette)" ] || fail "gbc ${p%%:*}: the Game Boy's palette written for the Game Boy Color"; ok
done

# a new options file takes SameBoy's lines from RetroArch's shared file, no other core's
fresh; printf 'gambatte_gb_colorization = "GBC"\nsameboy_rtc = "accurate"\nsameboy_mono_palette = "teal"\n' > "$X/data/retroarch/retroarch-core-options.cfg"
echo "ra_gb_palette.gb = grey" > "$S"; run gb sameboy
[ "$(cat "$O")" = "$(printf 'sameboy_rtc = "accurate"\nsameboy_mono_palette = "greyscale"')" ] || fail "from the shared file: $(cat "$O")"; ok

# Gambatte: upstream's arm, as before
fresh; echo "ra_gb_palette.gb = green" > "$S"; run gb gambatte
grep -qx 'gambatte_gb_internal_palette = "GB - DMG"' "$X/data/retroarch/config/Gambatte/Gambatte.opt" || fail "Gambatte's palette not written"; ok
[ ! -e "$O" ] || fail "Gambatte's run wrote SameBoy's file"; ok
# without the fork's file: SameBoy left alone, ra-coreopts still ends well
fresh; echo "ra_gb_palette.gb = green" > "$S"
sh "$X/ra-coreopts-nofork" gb /usr/lib/libretro/sameboy_libretro.so 2> "$X/err" || fail "without the fork's file: exited $?"; ok
[ ! -e "$O" ] && [ ! -s "$X/err" ] || fail "without the fork's file: something written or said"; ok

rm -rf "$X"
echo "coreopts: $n checks passed"
