#!/bin/sh
# The runner of the fork's checks (kiwami/tests/run-checks.sh) on made-up ones: the verdict (a check that fails, that is
# killed, whose wrapper is killed), each output under its name, the skipped lines, the number at once, each check's own
# folder, and an interrupted run, which starts nothing more and leaves no process; and ci.sh's arguments. Run by
# kiwami/tests/ci.sh, or by hand:
#   kiwami/tests/run-checks-test.sh
set -e
cd "$(dirname "$0")/../.."
T=$(mktemp -d)
RUN=''
trap '[ -z "$RUN" ] || kill "$RUN" 2>/dev/null || true; rm -rf "$T"' EXIT
n=0
fail() { echo "run-checks-test: FAIL: $*" >&2; [ ! -s "$T/out" ] || sed 's/^/  out: /' "$T/out" >&2; exit 1; }
ok() { n=$((n + 1)); }
mkdir "$T/tmp" "$T/seen"
export SEEN="$T/seen"
# list <name> <command>...: the list, a check for each pair
list() { while [ $# -gt 0 ]; do printf '%s\t%s\n' "$1" "$2"; shift 2; done > "$T/list"; }
# runs <exit code> <arguments...>: the runner on the list, its output in $T/out
runs() {
    want=$1; shift
    code=0
    TMPDIR=$T/tmp kiwami/tests/run-checks.sh "$@" < "$T/list" > "$T/out" 2>&1 || code=$?
    [ "$code" = "$want" ] || fail "exited $code, not $want"
    ok
}
has() { grep -qE -- "$1" "$T/out" || fail "no line like '$1'"; ok; }
hasnt() { ! grep -qE -- "$1" "$T/out" || fail "a line like '$1'"; ok; }
kept() { ls -d "$T"/tmp/kci.* 2>/dev/null | wc -l; }

# everything passes: a line each, the totals, no output, the folder gone
list one 'echo from-one; echo "one: kept and skipped files"' two 'echo "two: skipped, no tool"; echo "two: a part skipped (no file)"'
runs 0
has '^ok +[0-9]+ s  one$'; has '^ok +[0-9]+ s  two$'; has '^  two: skipped, no tool$'; has '^  two: a part skipped \(no file\)$'
has '^2 checks, 0 failed, [0-9]+ s, [0-9]+ at once$'; hasnt 'from-one'; hasnt 'kept and'
[ "$(kept)" = 0 ] || fail "a run that passed left its folder"; ok
# -v: the outputs of those that passed
runs 0 -v
has '^==== ok: one$'; has '^from-one$'

# one fails and one kills itself: the others still run, each is named with its output, the folder is kept
list good 'echo from-good' bad 'echo from-bad; echo and-stderr >&2; exit 7' killed 'echo from-killed; kill -KILL $$' last 'touch "$SEEN/last"'
runs 1 -j 1
has '^==== FAIL: bad \(exit 7\)$'; has '^from-bad$'; has '^and-stderr$'; has '^==== FAIL: killed \(exit 137\)$'; has '^from-killed$'
has '^FAIL +[0-9]+ s  bad$'; has '^4 checks, 2 failed, '; hasnt 'from-good'
[ -e "$SEEN/last" ] || fail "the check after the failed ones didn't run"; ok
[ "$(kept)" = 1 ] && grep -qF "$(ls -d "$T"/tmp/kci.*)" "$T/out" || fail "a failed run's folder isn't kept and named"; ok
rm -rf "$T"/tmp/kci.*
# a check's wrapper killed: the check didn't finish, which is a failure
list wrapper 'echo from-wrapper; kill -KILL $PPID; sleep 0.2'
runs 1
has "^==== FAIL: wrapper \(didn't finish\)$"; has '^from-wrapper$'; has '^1 checks, 1 failed, '
rm -rf "$T"/tmp/kci.*

# -j 2: six checks, each noting how many are running: two at some time, never three; KIWAMI_JOBS says so
c='touch "$SEEN/run.$$"; ls "$SEEN" | grep -c "^run\." >> "$SEEN/count"; sleep 0.3; ls "$SEEN" | grep -c "^run\." >> "$SEEN/count"; rm "$SEEN/run.$$"; echo "$KIWAMI_JOBS" >> "$SEEN/jobs"'
list a "$c" b "$c" c "$c" d "$c" e "$c" f "$c"
runs 0 -j 2
[ "$(sort -n "$SEEN/count" | tail -n 1)" = 2 ] || fail "-j 2: $(sort -n "$SEEN/count" | tail -n 1) checks at once"; ok
[ "$(sort -u "$SEEN/jobs")" = 2 ] || fail "-j 2: KIWAMI_JOBS is $(sort -u "$SEEN/jobs")"; ok

# each check's TMPDIR its own and empty, a number under the run's folder; no input, and no OUT
c='echo "$TMPDIR $(ls -A "$TMPDIR" | wc -l) $(wc -c) ${OUT-none}" >> "$SEEN/tmp"; echo x > "$TMPDIR/x"'
list a "$c" b "$c" c "$c"
OUT=$T/pictures runs 0
[ "$(sort -u "$SEEN/tmp" | grep -cE '/tmp/kci\.[^/]+/[0-9]+ 0 0 none$')" = 3 ] || fail "the checks' folders: $(cat "$SEEN/tmp")"; ok

# interrupted with two checks running, each with a server in the background, one of which has a session of its own:
# 130, no process left, the third never started, the folder kept
c='python3 -c "import time; time.sleep(300)" "$TMPDIR/server" & touch "$SEEN/started.$$"; sleep 300'
d='setsid python3 -c "import time; time.sleep(300)" "$TMPDIR/server" & touch "$SEEN/started.$$"; sleep 300'
for sig in TERM HUP; do
    list a "$c" b "$d" c 'touch "$SEEN/third"'
    rm -f "$SEEN"/started.*
    TMPDIR=$T/tmp kiwami/tests/run-checks.sh -j 2 < "$T/list" > "$T/out" 2>&1 & RUN=$!
    for i in $(seq 100); do [ "$(find "$SEEN" -name 'started.*' | wc -l)" != 2 ] || break; sleep 0.1; done
    [ "$(pgrep -f "$T/tmp/kci.*/server" | wc -l)" = 2 ] || fail "$sig: the two servers didn't start"
    kill "-$sig" "$RUN"
    code=0; wait "$RUN" || code=$?
    RUN=''
    [ "$code" = 130 ] || fail "$sig: exited $code, not 130"; ok
    has '^interrupted: 0 of 3 checks had ended'
    for p in $(cat "$T"/tmp/kci.*/*.pid); do ! kill -0 -- "-$p" 2>/dev/null || fail "$sig: a check's processes are still there"; done; ok
    [ -z "$(pgrep -f "$T/tmp/kci")" ] || fail "$sig: left running: $(pgrep -af "$T/tmp/kci")"; ok
    [ ! -e "$SEEN/third" ] || fail "$sig: the check that waited was started"; ok
    [ "$(kept)" = 1 ] || fail "$sig: the folder isn't kept"; ok
    rm -rf "$T"/tmp/kci.*
done

# wrong arguments, the runner's and ci.sh's, and an empty list
: > "$T/list"
runs 1
has 'no checks in the list'
for a in '-j 0' '-j' '-j x' '-j -1' '--nothing' 'folder'; do
    # shellcheck disable=SC2086
    runs 2 $a
    has '^usage: '
done
for a in '' '-j 0 .' '-j' '-j x .' '--nothing .' '/nonexistent' '. .' '-v'; do
    code=0
    # shellcheck disable=SC2086
    kiwami/tests/ci.sh $a > "$T/out" 2>&1 || code=$?
    [ "$code" = 2 ] || fail "ci.sh $a: exited $code, not 2"; ok
    has '^usage: .*ci\.sh '
done
echo "run-checks-test: all $n checks passed"
