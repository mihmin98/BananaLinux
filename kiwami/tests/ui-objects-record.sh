#!/bin/sh
# When the identity check (kiwami/tests/ui-objects.sh) is skipped, in a copy of it and of ui/: its key is the same for
# the same inputs, whatever a build left in ui/ and whatever ui/'s tests and assets hold, and another after a change to
# a source, a header, the Makefile, the script or a flag, or a file more or less; --if-changed skips on the key in the
# record, and a run that fails takes the record away. Nothing is compiled (CXX=false). Run by kiwami/tests/ci.sh:
#   kiwami/tests/ui-objects-record.sh
set -e
cd "$(dirname "$0")/../.."
if ! pkg-config --exists freetype2 libdrm zlib; then
    echo "ui-objects-record: skipped, no freetype2, libdrm or zlib (pkg-config)"
    exit 0
fi
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
fail() { echo "ui-objects-record: FAIL: $*" >&2; exit 1; }
export CXX=false
unset CXXFLAGS

mkdir -p "$T/ui/tests" "$T/ui/assets" "$T/kiwami/tests"
for f in ui/*; do
    case $f in ui/tests|ui/assets) ;; *) cp -a "$f" "$T/ui/" ;; esac
done
make -s -C "$T/ui" clean
C=$T/kiwami/tests/ui-objects.sh
R=$T/kiwami/tests/ui-objects.passed
cp kiwami/tests/ui-objects.sh "$C"
key() { "$C" --key || fail "--key exited $?"; }

K=$(key)
[ ${#K} = 64 ] || fail "the key is '$K'"
n=1
# same <what>, other <what>: the key now, against the first one
same() { [ "$(key)" = "$K" ] || fail "$1 changed the key"; n=$((n + 1)); }
other() { [ "$(key)" != "$K" ] || fail "$1 didn't change the key"; n=$((n + 1)); }
same "nothing"
mkdir -p "$T/ui/src/kiwami/obj/src" "$T/ui/rc-obj/cc"
touch "$T/ui/banana-ui" "$T/ui/banana-sync" "$T/ui/src/kiwami/obj/src/colors.cpp.o" "$T/ui/rc-obj/cc/rc_libretro.o"
same "what a build leaves"
echo x > "$T/ui/tests/x.cpp"; echo x > "$T/ui/assets/x.png"
same "a file in ui/tests/ and one in ui/assets/"
touch "$T/ui/src/stray.o"
other "an object make clean doesn't know"
rm "$T/ui/src/stray.o"
# changed <file>: a line more in it, then as it was
changed() {
    cp -a "$T/$1" "$T/kept"; echo >> "$T/$1"
    other "a change to $1"
    mv "$T/kept" "$T/$1"
}
changed ui/src/colors.cpp
changed ui/src/qr/qrcodegen.hpp
changed ui/Makefile
changed ui/src/kiwami/kiwami.mk
changed kiwami/tests/ui-objects.sh
touch "$T/ui/src/new.h"; other "a file added"; rm "$T/ui/src/new.h"
mv "$T/ui/src/colors.cpp" "$T/ui/src/colours.cpp"; other "a file renamed"; mv "$T/ui/src/colours.cpp" "$T/ui/src/colors.cpp"
mv "$T/ui/src/colors.cpp" "$T/kept"; other "a file removed"; mv "$T/kept" "$T/ui/src/colors.cpp"
export CXXFLAGS=-O1; other "CXXFLAGS"; unset CXXFLAGS
same "everything put back"

# the record: skipped on its key; without it, or with another, the check runs, and fails here
printf '%s\n%s\n' "$K" "2001-02-03 04:05" > "$R"
"$C" --if-changed > "$T/out" 2>&1 || fail "--if-changed with the key recorded: $(cat "$T/out")"
[ "$(cat "$T/out")" = "ui-objects: skipped, nothing it reads has changed since it passed on 2001-02-03 04:05" ] ||
    fail "--if-changed with the key recorded said: $(cat "$T/out")"
[ -e "$R" ] || fail "the skip took the record away"
cp -a "$T/ui/src/colors.cpp" "$T/kept"; echo >> "$T/ui/src/colors.cpp"
! "$C" --if-changed > "$T/out" 2>&1 || fail "a source changed: --if-changed passed: $(cat "$T/out")"
! grep -q skipped "$T/out" || fail "a source changed: skipped"
[ ! -e "$R" ] || fail "a failed run left the record"
mv "$T/kept" "$T/ui/src/colors.cpp"
same "the source put back"
! "$C" --if-changed > "$T/out" 2>&1 || fail "after a failed run: --if-changed passed: $(cat "$T/out")"
printf '%s\n%s\n' "$K" "2001-02-03 04:05" > "$R"
! "$C" > "$T/out" 2>&1 || fail "without --if-changed: passed on the record: $(cat "$T/out")"
[ ! -e "$R" ] || fail "without --if-changed: a failed run left the record"
echo "ui-objects-record: the key checked $n times, the skip and the record taken away after a failure"
