#!/bin/sh
# banana-ui built from objects, one file per call (ui/src/kiwami/kiwami.mk), is byte for byte the binary upstream's
# rule makes in one g++ call, unstripped and stripped. The two are built side by side in two copies of ui/ (the one
# call keeps one core busy for minutes): the paths differ, so one compiled into the binary would fail the comparison.
#   kiwami/tests/ui-objects.sh                this machine's g++, ALSA=0 as make ui builds it; then, on the objects,
#                                             what a change rebuilds (a .cpp, a header, the flags), the -j make is
#                                             given without one, and make clean
#   kiwami/tests/ui-objects.sh --if-changed   the same, skipped when nothing it reads has changed since it last passed
#                                             in this checkout (kiwami/tests/ui-objects.passed, which git ignores)
#   kiwami/tests/ui-objects.sh --key          what it reads, as one hash: that file's first line
#   kiwami/tests/ui-objects.sh <output dir>   a Buildroot output's target toolchain, with banana-ui.mk's command
#                                             (make -B, its CXXFLAGS and LDFLAGS) and Buildroot's strip
# KIWAMI_JOBS=<n>: the objects compiled <n> at once instead of one for each CPU.
set -e
cd "$(dirname "$0")/../.."
fail() { echo "ui-objects: $*" >&2; exit 1; }
OUT='' MODE=''
case ${1-} in
--if-changed|--key) MODE=$1 ;;
'') ;;
*) OUT=$(cd "$1" && pwd) ;;
esac
if [ -z "$OUT" ] && ! pkg-config --exists freetype2 libdrm zlib; then
    echo "ui-objects: skipped, no freetype2, libdrm or zlib (pkg-config)"
    exit 0
fi
# (no make above this one: the -j check needs make without one; ccache off, so each build really compiles)
unset MAKEFLAGS MFLAGS MAKELEVEL
export CCACHE_DISABLE=1

T=$(mktemp -d)
ONE_PID=
# tree <pid>: it and every process below it
tree() { for c in $(pgrep -P "$1"); do tree "$c"; done; echo "$1"; }
trap '[ -z "$ONE_PID" ] || kill $(tree "$ONE_PID") 2>/dev/null || true; rm -rf "$T"' EXIT
# (ui/ but its tests and assets, which the build doesn't read)
mkdir -p "$T/one/ui" "$T/obj"
for f in ui/*; do
    case $f in ui/tests|ui/assets) ;; *) cp -a "$f" "$T/one/ui/" ;; esac
done

if [ -n "$OUT" ]; then
    eval "$(make -s -C "$OUT" printvars QUOTED_VARS=YES \
        VARS='TARGET_CC TARGET_CXX PKG_CONFIG_HOST_BINARY TARGET_CFLAGS TARGET_CXXFLAGS TARGET_LDFLAGS TARGET_MAKE_ENV STRIPCMD')"
    [ -x "$TARGET_CXX" ] || fail "no target compiler in $OUT ($TARGET_CXX): build it first"
    # m <folder> <make's arguments...> (buildroot/package/banana-ui/banana-ui.mk's build command; CC and CFLAGS are for
    # rcheevos' C, which the host's cc would build otherwise)
    m() { D=$1; shift; eval "env $TARGET_MAKE_ENV make -s -B -C \"\$D\" CXX=\"\$TARGET_CXX\" CC=\"\$TARGET_CC\" \
        CFLAGS=\"\$TARGET_CFLAGS\" PKG_CONFIG=\"\$PKG_CONFIG_HOST_BINARY\" CXXFLAGS=\"\$TARGET_CXXFLAGS -O2\" \
        LDFLAGS=\"\$TARGET_LDFLAGS\" \"\$@\""; }
    strip_to() { cp "$1" "$2"; $STRIPCMD "$2"; }
    ON="$OUT's target toolchain"
else
    m() { D=$1; shift; make -s -C "$D" ALSA=0 "$@"; }
    strip_to() { strip -o "$2" "$1"; }
    ON="this machine's g++"
fi
m "$T/one/ui" clean >/dev/null

# What the check on this machine's g++ reads, as one hash: every file the builds start from, this script, the tools' and
# libraries' versions, and the variables that change a build. A system header changed under the same version isn't seen.
PASSED=kiwami/tests/ui-objects.passed
key() {
    {
        (cd "$T/one/ui" && find . ! -type d -print0 | LC_ALL=C sort -z | xargs -0 sha256sum)
        sha256sum < kiwami/tests/ui-objects.sh
        for c in "${CXX:-g++}" ld make; do $c --version 2>/dev/null | head -n 1; done
        getconf GNU_LIBC_VERSION || true
        for l in freetype2 libdrm zlib; do echo "$l $(pkg-config --modversion "$l")"; done
        for v in CXX CC CXXFLAGS CFLAGS LDFLAGS LDLIBS PKG_CONFIG PKG_CONFIG_PATH CPATH C_INCLUDE_PATH \
            CPLUS_INCLUDE_PATH LIBRARY_PATH KIWAMI_SERIAL; do eval "echo \"$v=\${$v-}\""; done
    } | sha256sum | cut -c1-64
}
if [ -z "$OUT" ]; then
    KEY=$(key)
    [ "$MODE" != --key ] || { echo "$KEY"; exit 0; }
    if [ "$MODE" = --if-changed ] && [ "$(sed -n 1p "$PASSED" 2>/dev/null)" = "$KEY" ]; then
        echo "ui-objects: skipped, nothing it reads has changed since it passed on $(sed -n 2p "$PASSED")"
        exit 0
    fi
    # (a run that fails or is interrupted leaves no record)
    rm -f "$PASSED"
fi

# the one call, as upstream builds it, in the background
cp -a "$T/one/ui" "$T/obj/ui"
m "$T/one/ui" KIWAMI_SERIAL=1 banana-ui & ONE_PID=$!
# from objects
U=$T/obj/ui
objects() { m "$U" ${KIWAMI_JOBS:+"-j$KIWAMI_JOBS"} "$@" banana-ui; }
objects
N=$(find "$U/src/kiwami/obj" -name '*.o' | wc -l)
[ "$N" -gt 0 ] || fail "no objects in src/kiwami/obj/"
cp "$U/banana-ui" "$T/objects"

# compare: the two binaries, once the one call has ended
compare() {
    wait "$ONE_PID" || { ONE_PID=; fail "$ON: the one call failed"; }
    ONE_PID=
    [ ! -e "$T/one/ui/src/kiwami/obj" ] || fail "KIWAMI_SERIAL=1 made src/kiwami/obj/"
    mv "$T/one/ui/banana-ui" "$T/one/banana-ui"
    cmp "$T/one/banana-ui" "$T/objects" || fail "$ON: the objects' banana-ui differs from the one call's"
    strip_to "$T/one/banana-ui" "$T/one.stripped"
    strip_to "$T/objects" "$T/objects.stripped"
    cmp "$T/one.stripped" "$T/objects.stripped" || fail "$ON: stripped, the objects' banana-ui differs from the one call's"
    echo "ui-objects: $ON: banana-ui from $N objects is the one call's, byte for byte, unstripped and stripped"
}
[ -z "$OUT" ] || { compare; exit 0; }

# what a change rebuilds: the objects newer than a mark made just before it (a second apart: mtimes can be coarse)
newer() { (cd "$U" && find src/kiwami/obj -name '*.o' -newer "$T/mark" | sort); }
change() { sleep 1; touch "$T/mark"; }

change; touch "$U/src/colors.cpp"; objects
[ "$(newer)" = src/kiwami/obj/src/colors.cpp.o ] || fail "src/colors.cpp changed, these were compiled: $(newer)"

H=src/qr/qrcodegen.hpp
(cd "$U" && grep -l "$H" $(find src/kiwami/obj -name '*.d') | sed 's/\.d$/.o/' | sort) > "$T/includers"
[ -s "$T/includers" ] && [ "$(wc -l < "$T/includers")" -lt "$N" ] || fail "$H: $(wc -l < "$T/includers") of $N objects include it"
change; touch "$U/$H"; objects
[ "$(newer)" = "$(cat "$T/includers")" ] || fail "$H changed: compiled $(newer | wc -l) objects, $(wc -l < "$T/includers") include it"

change; objects CXXFLAGS='-O2 -DKIWAMI_FLAGS_TEST'
[ "$(newer | wc -l)" = "$N" ] || fail "the flags changed: compiled $(newer | wc -l) of $N objects"
echo "ui-objects: a .cpp compiled its object again, $H the $(wc -l < "$T/includers") including it, the flags all $N"

make -n -p -C "$U" ALSA=0 banana-ui 2>/dev/null | grep -q '^MAKEFLAGS = .* -j[0-9]' || fail "make without -j wasn't given one"
make -s -C "$U" clean
[ ! -e "$U/src/kiwami/obj" ] || fail "make clean left src/kiwami/obj/"
echo "ui-objects: make without -j given one job per CPU; make clean removes src/kiwami/obj/"

compare
printf '%s\n%s\n' "$KEY" "$(date '+%Y-%m-%d %H:%M')" > "$PASSED.$$"
mv "$PASSED.$$" "$PASSED"
