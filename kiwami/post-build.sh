#!/bin/sh
# The fork's Buildroot post-build, run after upstream's (buildroot/board/rgds/post-build.sh) and after both rootfs
# overlays have been copied: changes to upstream's files in the image go here rather than a whole copy in the overlay.
#   post-build.sh <target dir> <board: rgds | rgds-plus | universal>
# (BR2_CONFIG, the board's .config, as Buildroot gives it to post-build scripts: the fork's options)
set -e
T=$1

# File sharing: the fork's secrets neither listed nor opened over SMB, as the share script keeps upstream's own:
# tailscaled's state (the handheld's keys in the tailnet), and RetroArch master's credentials file
# (retroarch-keychain.cfg, the RetroAchievements password and token from RetroArch's exit until the next scrub folds
# it into retroarch.cfg, and the .key a sealed build would leave). Upstream's veto line is matched exactly: if it
# moves or changes shape, the build stops here rather than sharing them. Each name ends in *, as upstream's do since
# its 64dcf57: exFAT drops a name's last dots when it looks one up, so "tailscaled.state." opened the file while
# ksmbd's match, letter for letter, found no veto.
S=$T/usr/libexec/banana/share
V='^	veto files = /.*/$'
[ "$(grep -c "$V" "$S")" = 1 ] || { echo "kiwami/post-build.sh: no single 'veto files' line in $S" >&2; exit 1; }
# veto <name> <its regex>: the name appended to upstream's line when the line doesn't have it yet, then looked for
# anywhere on it (the fork's names follow upstream's)
veto() {
    grep -q "^	veto files = /.*/$2/" "$S" || sed -i "/^	veto files = /s|\$|$1/|" "$S"
    grep -q "^	veto files = /.*/$2/" "$S" || { echo "kiwami/post-build.sh: $1 not vetoed in $S" >&2; exit 1; }
}
veto '*tailscaled.state*' '\*tailscaled\.state\*'
veto '*retroarch-keychain.*' '\*retroarch-keychain\.\*'

# The same files over File sharing's SFTP (upstream's c5572cc): sftp-session covers each file of its list with an empty
# read-only one, so the fork's are appended to that list (paths under the card, as upstream's are). Its "for f in
# banana/accounts.conf" line and the "; do" ending the list within the next two lines are matched exactly: if they move
# or change shape, the build stops here rather than serving the fork's secrets.
F=$T/usr/libexec/banana/sftp-session
[ "$(grep -c '^for f in banana/accounts\.conf ' "$F")" = 1 ] || { echo "kiwami/post-build.sh: no single 'for f in banana/accounts.conf' line in $F" >&2; exit 1; }
A=$(grep -n '^for f in banana/accounts\.conf ' "$F" | cut -d: -f1)
DO=$(awk -v a="$A" 'NR >= a && NR <= a + 2 && /; do$/ { print NR; exit }' "$F")
[ -n "$DO" ] || { echo "kiwami/post-build.sh: the list after 'for f in banana/accounts.conf' doesn't end in '; do' in $F" >&2; exit 1; }
# hide <path>: appended before the list's "; do" when the list doesn't have it yet, then looked for there
hide() {
    sed -n "${A},${DO}p" "$F" | grep -qF " $1" || sed -i "${DO}s|; do\$| $1; do|" "$F"
    sed -n "${A},${DO}p" "$F" | grep -qF " $1" || { echo "kiwami/post-build.sh: $1 not hidden in $F" >&2; exit 1; }
}
hide banana/tailscale/tailscaled.state
hide retroarch/retroarch-keychain.cfg
hide retroarch/retroarch-keychain.key

# The Game Boy Pokémon companion's credit: PokeDaisy's GPL-3.0 section 7(b) term asks for its line where the work shows
# credits (kiwami/GB-POKEMON.md), which is Settings > System > Credits. Added at the end of upstream's [Thanks]
# section, once; a credits.txt with no [Thanks] stops the build rather than leaving the line out. Written through a
# temporary, so a failed run leaves the file as it was.
K=$T/etc/banana/credits.txt
L='PokeDaisy / Lidor Itzhari = Game Boy Pokémon companion. Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy'
grep -qx '\[Thanks\]' "$K" || { echo "kiwami/post-build.sh: no [Thanks] section in $K" >&2; exit 1; }
if ! grep -qxF "$L" "$K"; then
    # (the line goes after the section's last name, or after its heading when it has none)
    awk -v line="$L" '
        /^\[.*\]$/ { in_t = ($0 == "[Thanks]"); if (in_t) at = NR }
        in_t && NF && !/^#/ && !/^\[/ { at = NR }
        { buf[NR] = $0 }
        END { for (i = 1; i <= NR; i++) { print buf[i]; if (i == at) print line } }' "$K" > "$K.tmp" ||
        { rm -f "$K.tmp"; exit 1; }
    mv "$K.tmp" "$K"
fi

# Over-the-air updates off (BR2_PACKAGE_KIWAMI_OTA_OFF): the update script's check, download and beta-login go to the
# fork's ota-off, which says why, through a first case arm before upstream's own. Upstream's "case $1 in" line is
# matched exactly: if it moves or changes shape, the build stops here rather than offering upstream's releases.
if [ -n "$BR2_CONFIG" ] && grep -qx 'BR2_PACKAGE_KIWAMI_OTA_OFF=y' "$BR2_CONFIG"; then
    U=$T/usr/libexec/banana/update
    [ -x "$T/usr/libexec/kiwami/ota-off" ] || { echo "kiwami/post-build.sh: no usr/libexec/kiwami/ota-off in the target" >&2; exit 1; }
    [ "$(grep -c '^case \$1 in$' "$U")" = 1 ] || { echo "kiwami/post-build.sh: no single 'case \$1 in' line in $U" >&2; exit 1; }
    grep -q '^check|download|beta-login) exec /usr/libexec/kiwami/ota-off ' "$U" ||
        sed -i '/^case \$1 in$/a check|download|beta-login) exec /usr/libexec/kiwami/ota-off "$@" ;;\t# kiwami: over-the-air updates off' "$U"
    grep -q '^check|download|beta-login) exec /usr/libexec/kiwami/ota-off ' "$U" || { echo "kiwami/post-build.sh: ota-off not hooked into $U" >&2; exit 1; }
fi
