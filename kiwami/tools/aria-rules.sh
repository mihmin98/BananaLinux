#!/bin/sh
# The Aria of Sorrow companion's rules of what can be reached with which souls
# (kiwami/rootfs/usr/share/banana/companions/aria/rules.txt), made from the ROM by aria-rules.cpp and corrected by
# aria-fixes.txt. The ROM is Castlevania: Aria of Sorrow, USA, plain or in a .zip or .7z; it stays on this PC.
#   aria-rules.sh <rom>             works the rules out (two minutes on 16 threads), holds them against a new game and two
#                                   saves' progress (kiwami/tests/aria/progress-*.txt), and writes the file if they fit
#   aria-rules.sh --verify <rom>    the same, and compares with the committed file instead of writing it (--check <rom> too)
#   aria-rules.sh --check           is the committed file made by the committed tool, rom.cpp and corrections? No ROM needed
set -eu
here=$PWD
cd "$(dirname "$0")/../.."
tool=kiwami/tools/aria-rules.cpp
rom_cpp=ui/src/kiwami/aria/rom.cpp
fixes=kiwami/tools/aria-fixes.txt
rules=kiwami/rootfs/usr/share/banana/companions/aria/rules.txt

die() { echo "aria-rules.sh: $*" >&2; exit 1; }
sum() { sha1sum "$1" | cut -d ' ' -f 1; }

what="make"
case ${1-} in
    --check|--verify) what=${1#--}; shift;;
    -*|'') sed -n '2,/^set /s/^# \{0,1\}//p' "$0" >&2; exit 2;;
esac
if [ "$what" = check ] && [ $# = 0 ]; then
    [ "$(sed -n 's/^made //p' "$rules")" = "$(sum $tool) $(sum $rom_cpp) $(sum $fixes)" ] ||
        die "$rules wasn't made by the tool, rom.cpp and corrections here: run it with the ROM"
    [ "$(sed -n 's/^fixes //p' "$rules")" = "$(grep -c '^[^#]' $fixes)" ] || die "$rules doesn't have every correction"
    size=$(wc -c < "$rules")
    [ "$size" -lt 65536 ] || die "$rules is $size bytes, 64 KB is the most"
    # it still builds with rom.h as it is
    ${CXX:-g++} -std=c++17 -Wall -Wextra -Werror -fsyntax-only -DSOURCE='""' -I ui/src $tool
    echo "aria-rules: $rules is this tool's, $size bytes"
    exit 0
fi
[ $# = 1 ] || die "one ROM"
case $1 in /*) ;; *) set -- "$here/$1";; esac
[ -r "$1" ] || die "can't read $1"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
make -s -C ui kiwami-c
# shellcheck disable=SC2046 # (the objects' names have no spaces)
${CXX:-g++} -std=c++17 -O3 -ffp-contract=off -Wall -Wextra -Werror -DSOURCE="\"$tool\"" -I ui/src -o "$tmp/aria-rules" $tool $rom_cpp \
    ui/src/kiwami/aria/romfile.cpp ui/src/kiwami/ra7z.cpp ui/src/zip.cpp ui/src/zipdir.cpp ui/src/nds/nitro.cpp \
    $(find ui/src/kiwami/third_party/lzma -name '*.kiwami.o') -lz -lpthread
"$tmp/aria-rules" "$1" "$tmp/rules.txt" $rom_cpp $fixes kiwami/tests/aria || die "the rules don't fit the game: nothing written"
if [ "$what" = make ]; then
    mkdir -p "$(dirname "$rules")"
    cp "$tmp/rules.txt" "$rules"
    echo "aria-rules: $rules written, $(wc -c < "$rules") bytes"
else
    cmp "$tmp/rules.txt" "$rules" || die "$rules isn't what the ROM gives now"
    echo "aria-rules: $rules is what the ROM gives"
fi
