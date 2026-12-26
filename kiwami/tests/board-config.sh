#!/bin/sh
# A board's configuration with the fork's options, without building anything. Run by kiwami/tests/ci.sh, or by hand:
#   kiwami/tests/board-config.sh <buildroot dir> rgds|rgds_plus|universal
#   kiwami/tests/board-config.sh <buildroot dir> --serial
# A board configures with the fork's tree and options over upstream's, keeping all of the fork's options, its packages
# built in parallel among them; then its RetroArch is checked (kiwami/tests/retroarch-pin.sh): master as the board
# resolves it with the fork's options (the pin, the fork's hash file, patches and options), and upstream's with the
# option off. --serial: rgds_plus with KIWAMI_SERIAL=1, without per-package directories, as upstream's.
set -e
usage() { echo "usage: $0 <buildroot dir> rgds|rgds_plus|universal|--serial" >&2; exit 2; }
[ $# = 2 ] && [ -d "$1" ] || usage
case $2 in rgds|rgds_plus|universal|--serial) ;; *) usage ;; esac
BR=$(cd "$1" && pwd)
b=$2
cd "$(dirname "$0")/../.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

if [ "$b" = --serial ]; then
    O=$T/kiwami-config-rgds_plus-serial
    make -s -C "$BR" BR2_EXTERNAL="$PWD/buildroot:$PWD/kiwami" O="$O" banana_rgds_plus_defconfig
    KIWAMI_SERIAL=1 kiwami/configure.sh "$BR" "$O"
    ! grep -q '^BR2_PER_PACKAGE_DIRECTORIES=y' "$O/.config" || { echo "rgds_plus: per-package directories with KIWAMI_SERIAL=1" >&2; exit 1; }
    echo "rgds_plus: configured with KIWAMI_SERIAL=1, without per-package directories"
    # (a bad value stops, taking the defconfig's .config with it)
    ! KIWAMI_SERIAL=yes kiwami/configure.sh "$BR" "$O" 2>/dev/null || { echo "configure.sh: KIWAMI_SERIAL=yes accepted" >&2; exit 1; }
    [ ! -e "$O/.config" ] || { echo "configure.sh: KIWAMI_SERIAL=yes left $O/.config" >&2; exit 1; }
    exit 0
fi

O=$T/kiwami-config-$b
make -s -C "$BR" BR2_EXTERNAL="$PWD/buildroot:$PWD/kiwami" O="$O" banana_${b}_defconfig
KIWAMI_SERIAL= kiwami/configure.sh "$BR" "$O"
grep -qx 'BR2_PER_PACKAGE_DIRECTORIES=y' "$O/.config" || { echo "$b: no per-package directories" >&2; exit 1; }
echo "$b: configured"
kiwami/tests/retroarch-pin.sh "$BR" "$O"
