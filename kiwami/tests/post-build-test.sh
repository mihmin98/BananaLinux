#!/bin/sh
# The fork's post-build script (kiwami/post-build.sh) on made-up target folders. Run by kiwami/tests/ci.sh, or by hand:
#   kiwami/tests/post-build-test.sh
set -e
cd "$(dirname "$0")/../.."

# post-build.sh vetoes tailscaled's state and RetroArch master's credentials file in upstream's share script, and
# hides them in its SFTP session's list (sftp-session), each once and the same on a second run, and stops the build
# when either line isn't there
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/usr/libexec/banana" "$T/etc/banana"
cp system/rootfs/usr/libexec/banana/share system/rootfs/usr/libexec/banana/sftp-session "$T/usr/libexec/banana/"
cp system/rootfs/etc/banana/systems.conf system/rootfs/etc/banana/credits.txt "$T/etc/banana/"
sh kiwami/post-build.sh "$T" rgds
SH=$T/usr/libexec/banana/share
for v in '\*tailscaled\.state\*' '\*retroarch-keychain\.\*'; do
    grep -q "^	veto files = /.*/$v/" "$SH" || { echo "post-build: no veto for $v" >&2; exit 1; }
    [ "$(grep '^	veto files = ' "$SH" | grep -o "$v/" | wc -l)" = 1 ] || { echo "post-build: $v vetoed more than once" >&2; exit 1; }
done
SF=$T/usr/libexec/banana/sftp-session
for v in banana/tailscale/tailscaled.state retroarch/retroarch-keychain.cfg retroarch/retroarch-keychain.key; do
    [ "$(sed -n '/^for f in banana\/accounts\.conf /,/; do$/p' "$SF" | grep -oF " $v" | wc -l)" = 1 ] ||
        { echo "post-build: $v not in sftp-session's list once" >&2; exit 1; }
done
diff system/rootfs/usr/libexec/banana/sftp-session "$SF" | grep -q '^> .*; do$' && [ "$(diff system/rootfs/usr/libexec/banana/sftp-session "$SF" | grep -c '^[<>]')" = 2 ] ||
    { echo "post-build: sftp-session changed beyond its list's last line" >&2; exit 1; }
sh -n "$SF" || { echo "post-build: sftp-session no longer parses" >&2; exit 1; }
cp "$SH" "$T/share.once"
cp "$SF" "$T/sftp.once"

# ... leaves the systems list as upstream wrote it (upstream lists .7z games on N64 and the DS since 0.6.0, which the
# fork added to N64's line before), and changes nothing more on a second run
cmp -s "$T/etc/banana/systems.conf" system/rootfs/etc/banana/systems.conf || { echo "post-build: systems.conf changed" >&2; exit 1; }
sh kiwami/post-build.sh "$T" rgds
cmp -s "$SH" "$T/share.once" || { echo "post-build: a second run changed the share script" >&2; exit 1; }
cmp -s "$SF" "$T/sftp.once" || { echo "post-build: a second run changed sftp-session" >&2; exit 1; }

# ... and adds PokeDaisy's credit (its GPL-3.0 7(b) line, kiwami/GB-POKEMON.md) to the credits, as the last name of
# upstream's [Thanks], once (the same after the second run above), and stops the build when there's no [Thanks]
K=$T/etc/banana/credits.txt
P='PokeDaisy / Lidor Itzhari = Game Boy Pokémon companion. Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy'
[ "$(grep -cxF "$P" "$K")" = 1 ] || { echo "post-build: PokeDaisy's credit $(grep -cxF "$P" "$K") times in credits.txt" >&2; exit 1; }
[ "$(awk '/^\[/ { in_t = ($0 == "[Thanks]") } in_t && NF && !/^[#[]/ { last = $0 } END { print last }' "$K")" = "$P" ] ||
    { echo "post-build: PokeDaisy's credit isn't [Thanks]' last name" >&2; exit 1; }
grep -vxF "$P" "$K" | cmp -s - system/rootfs/etc/banana/credits.txt || { echo "post-build: credits.txt changed beyond PokeDaisy's line" >&2; exit 1; }
sed '/^\[Thanks\]$/d' system/rootfs/etc/banana/credits.txt > "$K"
! sh kiwami/post-build.sh "$T" rgds 2>"$T/err" || { echo "post-build: no failure without [Thanks]" >&2; exit 1; }
grep -q 'no \[Thanks\] section' "$T/err" || { echo "post-build: the failure doesn't name [Thanks]: $(cat "$T/err")" >&2; exit 1; }
[ ! -e "$K.tmp" ] || { echo "post-build: left the credits' temporary behind" >&2; exit 1; }
cp system/rootfs/etc/banana/credits.txt "$K"

cp "$SH" "$T/share.good"
sed -i '/veto files/d' "$T/usr/libexec/banana/share"
! sh kiwami/post-build.sh "$T" rgds 2>/dev/null || { echo "post-build: no failure without the veto line" >&2; exit 1; }
cp "$T/share.good" "$SH"
cp system/rootfs/usr/libexec/banana/sftp-session "$SF"
sed -i 's/; do$/ do/' "$SF"
! sh kiwami/post-build.sh "$T" rgds 2>"$T/err" || { echo "post-build: no failure without sftp-session's list" >&2; exit 1; }
grep -q 'sftp-session' "$T/err" || { echo "post-build: the failure doesn't name sftp-session: $(cat "$T/err")" >&2; exit 1; }
rm -rf "$T"
echo "post-build: veto, SFTP's hidden files, the systems list left alone and PokeDaisy's credit checked"

# ... and, with BR2_PACKAGE_KIWAMI_OTA_OFF in the board's .config, sends the update script's check, download and
# beta-login to ota-off (once, the same on a second run, nothing without the option, a stop without upstream's case
# line); ota-off then says why where Settings shows each one's answer (list and apply, the card's packages, stay upstream's)
T=$(mktemp -d)
mkdir -p "$T/usr/libexec/banana" "$T/usr/libexec/kiwami" "$T/etc/banana" "$T/data/updates" "$T/run"
cp system/rootfs/usr/libexec/banana/share system/rootfs/usr/libexec/banana/sftp-session system/rootfs/usr/libexec/banana/update "$T/usr/libexec/banana/"
cp kiwami/rootfs/usr/libexec/kiwami/ota-off "$T/usr/libexec/kiwami/"
cp system/rootfs/etc/banana/systems.conf system/rootfs/etc/banana/credits.txt "$T/etc/banana/"
U=$T/usr/libexec/banana/update
echo '# BR2_PACKAGE_KIWAMI_OTA_OFF is not set' > "$T/off.config"
echo 'BR2_PACKAGE_KIWAMI_OTA_OFF=y' > "$T/on.config"
BR2_CONFIG=$T/off.config sh kiwami/post-build.sh "$T" rgds
cmp -s "$U" system/rootfs/usr/libexec/banana/update || { echo "ota-off: the update script changed with the option off" >&2; exit 1; }
BR2_CONFIG=$T/on.config sh kiwami/post-build.sh "$T" rgds
BR2_CONFIG=$T/on.config sh kiwami/post-build.sh "$T" rgds
[ "$(grep -c 'ota-off' "$U")" = 1 ] || { echo "ota-off: hooked $(grep -c 'ota-off' "$U") times into the update script" >&2; exit 1; }
[ "$(grep -A1 '^case \$1 in$' "$U" | tail -n 1 | cut -c1-26)" = 'check|download|beta-login)' ] ||
    { echo "ota-off: its case isn't the first: $(grep -A1 '^case \$1 in$' "$U" | tail -n 1)" >&2; exit 1; }
sh -n "$U"
# (the image's paths, here in $T)
sed -i "s|/usr/libexec/kiwami/ota-off|$T/usr/libexec/kiwami/ota-off|" "$U"
upd() { BANANA_DATA=$T/data BANANA_RUN=$T/run BANANA_BOARD=rgds BANANA_VERSION=0.5.0.1 sh "$U" "$@"; }
! upd check > "$T/out" 2>&1 || { echo "ota-off: the check succeeded" >&2; exit 1; }
grep -qx 'state=error' "$T/data/updates/.check" && grep -q '^error=updates over the air are off in this build of the kiwami fork' "$T/data/updates/.check" ||
    { echo "ota-off: the check's answer: $(cat "$T/data/updates/.check")" >&2; exit 1; }
rm -f "$T/data/updates/.check"
upd check --daily || { echo "ota-off: the daily check failed" >&2; exit 1; }
[ ! -e "$T/data/updates/.check" ] || { echo "ota-off: the daily check wrote an answer" >&2; exit 1; }
! upd download 2>/dev/null || { echo "ota-off: the download succeeded" >&2; exit 1; }
grep -q '^failed: updates over the air are off' "$T/run/update-download" || { echo "ota-off: the download's answer: $(cat "$T/run/update-download")" >&2; exit 1; }
! echo secret | upd beta-login > "$T/out" || { echo "ota-off: the beta login succeeded" >&2; exit 1; }
grep -q 'banana-rgds-<version>.update.tar' "$T/out" || { echo "ota-off: the beta login's answer: $(cat "$T/out")" >&2; exit 1; }
cp system/rootfs/usr/libexec/banana/update "$U"; sed -i 's/^case \$1 in$/case "$1" in/' "$U"
! BR2_CONFIG=$T/on.config sh kiwami/post-build.sh "$T" rgds 2>/dev/null || { echo "ota-off: no failure without upstream's case line" >&2; exit 1; }
echo "post-build: over-the-air updates off checked"
