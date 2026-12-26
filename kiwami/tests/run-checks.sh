#!/bin/sh
# Runs checks side by side, every one of them even when another fails:
#   <the list> | kiwami/tests/run-checks.sh [-j <n>] [-v]
# The list has a check on each line, "<name><tab><command>", the longest first. <n> run at once, by default half the
# computer's threads (each check has KIWAMI_JOBS=<n>, for what it runs side by side itself). A line is printed as each
# one ends: ok or FAIL, its seconds, its name. Then the whole output of those that failed (-v: of all), the lines that
# say what was skipped ("skipped, <why>" or "skipped (<why>)"), and the totals. Exits 0 when every check did, 1 when one
# failed or didn't finish, 2 for a wrong argument, 130 when interrupted, its checks stopped.
# Each run has a new folder in TMPDIR, and each check a new one in it, its number, as its own TMPDIR (not its name: some
# tests look for a word in a path; and short: a Unix socket's path has 107 characters at most). The run's is removed when
# everything passed, else kept and named: <number>.log is a check's output.
TAB=$(printf '\t')

# --one <number>, for xargs below: one check of the list, in a session of its own, so all of it can be stopped
if [ "${1-}" = --one ]; then
    n=$2
    echo $$ > "$KIWAMI_CHECKS/$n.pid"
    [ ! -e "$KIWAMI_CHECKS/stop" ] || exit 0
    line=$(sed -n "${n}p" "$KIWAMI_CHECKS/list")
    mkdir "$KIWAMI_CHECKS/$n"
    began=$(date +%s)
    TMPDIR=$KIWAMI_CHECKS/$n sh -c "${line#*"$TAB"}" < /dev/null > "$KIWAMI_CHECKS/$n.log" 2>&1
    code=$?
    took=$(($(date +%s) - began))
    [ "$code" = 0 ] && word=ok || word=FAIL
    printf '%-4s %4d s  %s\n' "$word" "$took" "${line%%"$TAB"*}"
    echo "$code" > "$KIWAMI_CHECKS/$n.code"
    exit 0
fi

usage() { echo "usage: <the list> | $0 [-j <n>] [-v]" >&2; exit 2; }
JOBS=$(($(nproc) / 2)) VERBOSE=''
[ "$JOBS" -ge 1 ] || JOBS=1
while [ $# -gt 0 ]; do
    case $1 in
    -j) [ $# -ge 2 ] || usage; JOBS=$2; shift ;;
    -v) VERBOSE=1 ;;
    *) usage ;;
    esac
    shift
done
case $JOBS in ''|0*|*[!0-9]*) usage ;; esac

KIWAMI_CHECKS=$(mktemp -d "${TMPDIR:-/tmp}/kci.XXXXXX") || exit 1
KIWAMI_JOBS=$JOBS
export KIWAMI_CHECKS KIWAMI_JOBS
# (OUT is where some tests put their pictures: one folder for several of them)
unset OUT
cat > "$KIWAMI_CHECKS/list"
ALL=$(wc -l < "$KIWAMI_CHECKS/list")
[ "$ALL" -gt 0 ] || { echo "run-checks: no checks in the list" >&2; rm -rf "$KIWAMI_CHECKS"; exit 1; }
BEGAN=$(date +%s)

# unfinished: the process groups of the checks started that haven't ended. (No -- before a group in kill: dash's own kill
# takes it for a process number, and stops nothing)
unfinished() {
    for p in "$KIWAMI_CHECKS"/*.pid; do
        [ -s "$p" ] && [ ! -e "${p%.pid}.code" ] && g=$(cat "$p") && kill -0 "-$g" 2>/dev/null && echo "$g"
    done
}
# Interrupted: no more checks started, then those running asked to end, twice (a script that was waiting for a command
# runs its own clean-up once that has ended), and killed when they haven't after a few seconds. What a check started in
# another session (the Tailscale helper's tailscaled) is known by its folder.
# shellcheck disable=SC2329
stop() {
    trap '' INT TERM HUP
    : > "$KIWAMI_CHECKS/stop"
    kill "$XARGS" 2>/dev/null
    wait "$XARGS" 2>/dev/null
    for i in 1 2; do
        for g in $(unfinished); do kill -TERM "-$g" 2>/dev/null; done
        sleep 0.5
    done
    for i in $(seq 20); do [ -n "$(unfinished)" ] || break; sleep 0.1; done
    for g in $(unfinished); do kill -KILL "-$g" 2>/dev/null; done
    pkill -KILL -f -- "$KIWAMI_CHECKS/"
    ended=$(find "$KIWAMI_CHECKS" -maxdepth 1 -name '*.code' | wc -l)
    echo "interrupted: $ended of $ALL checks had ended; their outputs are in $KIWAMI_CHECKS"
    exit 130
}
XARGS=''
trap stop INT TERM HUP
# (in the background, so that a signal is handled at once. A shell starts what it puts there with SIGINT and SIGQUIT
# ignored: the checks get them back as they are for a command)
seq "$ALL" | xargs -P "$JOBS" -I '{}' setsid env --default-signal=INT,QUIT sh "$0" --one '{}' &
XARGS=$!
wait "$XARGS"
trap '' INT TERM HUP

# The verdict is each check's own exit code, never xargs': one without a code was killed, or never started
failed=0 n=0
: > "$KIWAMI_CHECKS/skipped"
while IFS=$TAB read -r name command; do
    n=$((n + 1))
    code=$(cat "$KIWAMI_CHECKS/$n.code" 2>/dev/null)
    if [ "$code" != 0 ]; then
        failed=$((failed + 1))
        echo
        if [ -n "$code" ]; then echo "==== FAIL: $name (exit $code)"; else echo "==== FAIL: $name (didn't finish)"; fi
        cat "$KIWAMI_CHECKS/$n.log" 2>/dev/null
    elif [ -n "$VERBOSE" ]; then
        echo
        echo "==== ok: $name"
        cat "$KIWAMI_CHECKS/$n.log"
    fi
    grep -hE 'skipped(,| \()' "$KIWAMI_CHECKS/$n.log" 2>/dev/null >> "$KIWAMI_CHECKS/skipped"
done < "$KIWAMI_CHECKS/list"
echo
if [ -s "$KIWAMI_CHECKS/skipped" ]; then
    echo "skipped:"
    sed 's/^/  /' "$KIWAMI_CHECKS/skipped"
fi
echo "$ALL checks, $failed failed, $(($(date +%s) - BEGAN)) s, $JOBS at once"
[ "$failed" = 0 ] || { echo "their outputs and folders are in $KIWAMI_CHECKS"; exit 1; }
rm -rf "$KIWAMI_CHECKS"
