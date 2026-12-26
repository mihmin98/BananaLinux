# 0049 Faster checks: plan

Issue: #49 · Branch: `k/0049-faster-checks` · Investigation: [investigation.md](investigation.md) · Status: done

## Summary

`kiwami/tests/ci.sh` becomes a list of about fifty checks, and a small runner (`run-checks.sh`: `sh` and `xargs -P`)
runs them side by side, half the computer's threads at once. Every check runs even when another fails, each in a
numbered folder of its own. The output is one line a check with its time, the whole output of those that failed, and
what was skipped. The checks written into `ci.sh` move to scripts of their own. The identity check (`ui-objects.sh`)
overlaps its two builds, and is skipped when nothing it reads has changed since it last passed in this checkout.

From 627 s to one or two minutes without the identity check, and about three with it.

## Acceptance criteria

- **A1**: given a commit, when the old and the new `ci.sh` run on it, then each result line the old one prints is in the
  new one's outputs too (`-v`), apart from numbers that differ from run to run, and every check of the old one is in
  the list.
- **A2**: given a check that exits with an error, is killed, or never finishes, when the run ends, then all the others
  still ran (unless its own wrapper was killed, which stops new ones), its whole output is shown under its name, and
  `ci.sh` exits 1.
- **A3**: given `-j <n>`, then never more than `n` checks run at once; without it, half of `nproc`, at least one. A bad
  value, an unknown option or no Buildroot folder prints the usage and exits 2.
- **A4**: given a run, then each check prints one line as it ends (`ok` or `FAIL`, its time, its name), and the end
  lists every skipped part with its reason, the number of checks, how many failed, and the whole time. With `-v` the
  outputs of the checks that passed are printed too.
- **A5**: given a run, then each check's `TMPDIR` is a new folder of its own, `<run>/<number>`. The run's folder is
  removed when everything passed, and kept and named when something failed or the run was interrupted.
- **A6**: given a run that gets Ctrl-C, SIGTERM or SIGHUP, then it exits 130 within a few seconds, starts no more checks,
  and leaves no process of its checks behind (their servers included).
- **A7**: given the identity check passed in this checkout, when `ci.sh` runs again with nothing changed that it reads,
  then it is skipped, and the summary says so with the date it passed. It runs in full after a change to a file of
  `ui/` (but its tests and assets), the script itself, the compiler, linker, make or a library's version, or a variable
  that changes the build; and after a run that failed or was interrupted.
- **A8**: given `--full`, or a fresh checkout or worktree, then the identity check runs in full. So does
  `ui-objects.sh` run by hand.
- **A9**: `synctimes-units` passes however late the first phase starts after the sync.
- **A10**: given several tests that each start upstream's stand-in RomM at the same moment, then each has a port of its own
  that nothing else can take in between, and none waits on another's server.
- **A11**: on the development computer (16 threads, nothing else running), at the default `-j`, `ci.sh` takes under two
  minutes when the identity check is skipped, and under three and a half when it runs.
- **A12**: it passes three times in a row alone, twice at once (two runs in one checkout), and beside
  `ui/tests/run.sh`, which passes too.
- **A13**: `kiwami/tests/ci.sh <buildroot dir>` stays the way to call it, no upstream file changes, and each script still
  runs by hand as before.

## Risks

- **A check lost in the move** (A1). Step 2 moves the checks while `ci.sh` still runs them one after another, so its
  output is compared with the old one's before anything runs side by side; the final check compares again.
- **A failure that doesn't fail the whole** (A2). The verdict doesn't rest on `xargs`' exit code: each number in the list
  must have left an exit code of 0. `run-checks-test.sh` checks it on made-up checks, and is itself one of the checks.
- **A record that is too generous** (A7). The key is made from the copy the check builds, every file in it, after
  `make clean`, not from a list of names. What it can't see is a system header changed without its package's version
  changing. Reviews and the final check use a fresh worktree or `--full`.
- **Tests that fail on a busy computer.** The two kinds found are fixed (A9, A10). Three that didn't fail are watched in
  the final check's runs: `ra-ui.sh`'s frame time under a millisecond, `tailscale-icon-ui.sh`'s shots within a minute,
  `tailscale-helper.sh`'s overlapping switches. If one fails there, the step stops and we decide.
- **A killed runner.** SIGKILL can't be caught: the checks already started then go on to their end, as `ci.sh`'s current
  one does today. Not covered.
- **A long `TMPDIR`.** A Unix socket's path is at most 107 characters, and `tailscale-helper.sh`'s is under its folder:
  103 in this session's scratchpad. The run's folder has a short name (`kci.XXXXXX`), and the test says so plainly when
  the path is too long.
- **dash.** GitHub's `sh` is dash, which isn't on this computer (`sh` is bash). The new scripts are POSIX, checked with
  `shellcheck -s dash`; not run on dash, since this fork doesn't use GitHub's CI.
- **Performance and footprint.** On the device: none, nothing of the image changes. On the computer: at the default, eight
  checks at once, plus the objects' build, which gets the same `-j`.
- **Conflicts with upstream**: none expected; no upstream file changes.

## Mockups

n/a

## Steps

Each step is one commit, and leaves the tree building and the checks passing.

Checked on throwaway copies while planning: the runner on made-up checks (a failure, a killed check, a killed wrapper,
an interrupt that left nothing alive); the two builds in two folders side by side (identical; the objects done in 26 s
at `-j8`, the one call in 147 s with other work beside it, so that call sets the whole's time); the stand-in on a port
the kernel picks; three boards configured at once, each with its RetroArch check (29 s, the Buildroot checkout
unchanged); and both load-sensitive failures, reproduced on purpose.

### 1. Tests that a busy computer can fail

- **Files**: `kiwami/tests/synctimes-units.cpp` (changed); `kiwami/tests/fake-romm-port.py` (new);
  `kiwami/tests/romm-bios.sh`, `romm-hash.sh`, `romm-incremental.sh`, `romm-installs.sh`, `romm-lookup.sh`,
  `sync-times.sh` (changed); `kiwami/tests/ci.sh` (changed: runs the new script's self-test)
- **Change**:
  - `testTracker()` (`synctimes-units.cpp:76-81`): `usleep(2000)` between `start()` and the first `seen()`, and the
    check becomes `f.sync > 0 && f.phase >= f.sync + 2`: the phase starts when its first status comes, not when the sync
    does. `synctimes.h` stays as it is.
  - `testThrottle()` (`:148`): at most 4 lines for 1000 ticks holds only if they take under half a second. It becomes
    `lines.size() <= 3 + <milliseconds the loop took> / TICK_MS`, measured with `synctimes::monoMs()`.
  - `fake-romm-port.py <port file> <library dir>`: runs upstream's `ui/tests/fake-romm.py` as it is, with port 0, so the
    kernel gives it a free port that is its own at once. `http.server.ThreadingHTTPServer` is replaced, before
    upstream's script subclasses it, by one whose `server_activate()` writes the port to the file (to `.new`, then
    renamed, as `romm-kiwami.py` does); then `sys.argv = [<upstream's>, "0", <library>]` and `runpy.run_path(...,
    run_name="__main__")`. The environment (`FAKE_ROMM_*`) passes through.
    `--self-test`: eight started at once have eight different ports, and each answers `/api/heartbeat`.
  - The six scripts: `port()` and the port picked in advance go. They start `fake-romm-port.py "$T/up.port" "$L"`, wait
    for the file, then for the heartbeat, as they do now. `sync-times.sh`'s `serve()` removes the file before each
    start, so an old server's port is never read.
- **Tests**: before the fix, with only the pause added, `synctimes-units` fails with `FAIL ...:81: f.sync > 0 && f.sync
  == f.phase`; with the port taken by another server, the old lines get `Address already in use` from the stand-in and
  the heartbeat from the other server. After it: `synctimes-units` 300 times, 16 at a time, passes; the self-test; the
  six scripts, run side by side; `sh -n` and `shellcheck -s dash` on them.
- **Commit**: `Faster checks: tests that a busy computer could fail`

### 2. The checks written into ci.sh, in scripts of their own

- **Files**, new, all in `kiwami/tests/`:
  - `sources.sh`: the shell scripts parse (`ci.sh:8-11`), the vendored libraries' checksums (`:29-31`), `ra-server.py`
    compiles (`:92-93`);
  - `units.sh [main|statusbar|panelstatus|clocks|gbpk|aria]...`: the unit tests (`:33-89`), all of them without an
    argument; it runs `make -s -C ui kiwami-c` first, which does nothing when that is up to date;
  - `gbpk-data.sh`: the companion's data and PokeDaisy's reference data (`:133-157`, `:163-207`);
  - `gbpk-roms-madeup.sh`: `gbpk-roms.sh` on made-up folders (`:216-296`), with `GBPK_ROMS_OUT` in its own folder;
  - `post-build-test.sh`: `post-build.sh`'s two parts (`:347-437`);
  - `board-config.sh <buildroot dir> <board>|--serial`: one board configured with the fork's options (`:443-450`), then
    `retroarch-pin.sh` on that output alone; `--serial` is `rgds_plus` with `KIWAMI_SERIAL=1` and the bad value
    (`:452-460`).

  Changed: `kiwami/tests/ci.sh`; `ui/src/kiwami/kiwami.mk` (the comment at `:11`), `kiwami/GB-POKEMON.md` (`:1049`) and
  `kiwami/DEPENDENCIES.md` (rcheevos' line), which name `ci.sh` as the place of the unit tests.
- **Change**: the code moves as it is, with its comments, its messages and its order. `ci.sh` still runs everything one
  after another, now by calling the scripts. `T=$(mktemp -d)` gets a `trap` that removes it, since each is now a script.
  Only two things differ: each board gets `retroarch-pin.sh` to itself, so its "off" part runs for all three boards
  instead of `rgds` alone, and nothing has to wait for the three outputs; and `aria-rules.sh --check` and
  `aria-definition.py` are called from `ci.sh` directly.
- **Tests**: the old `ci.sh`'s output (one run in the background at this step's start, about ten minutes) against the
  new scripts' outputs, run side by side: sorted, the result lines are the same but for the extra "off" lines. Each
  script run by hand from another folder. `sh -n`, and `shellcheck` as `ci.yml` calls it.
- **Commit**: `Faster checks: the checks written into ci.sh are scripts of their own`

### 3. The identity check overlaps its builds, and can be skipped when nothing changed

- **Files**: `kiwami/tests/ui-objects.sh` (changed); `kiwami/tests/ui-objects-record.sh` (new);
  `kiwami/tests/.gitignore` (new: `/ui-objects.passed`); `kiwami/tests/ci.sh` (changed); `docs/FORK.md` (changed, *banana-ui
  from objects*)
- **Change**:
  - Two copies of `ui/`, `$T/one/ui` and `$T/obj/ui`. The one call builds in the first, in the background; the objects,
    and then what a change rebuilds, in the second. The comparison comes when both are done, and a failure of either
    ends both. The objects' build gets `-j$KIWAMI_JOBS` when that is set (the runner's number), else make's own.
    The same code serves `ui-objects.sh <output dir>`: a path that ended up in a binary would fail the comparison, never
    pass it.
  - The key: after `make clean` in the copy, the SHA-256 of every file in it with its name, sorted; of the script; the
    first lines of `$CXX --version`, `ld --version` and `make --version`; the C library's version; `pkg-config
    --modversion` of freetype2, libdrm and zlib; and the values of `CXX`, `CC`, `CXXFLAGS`, `CFLAGS`, `LDFLAGS`, `LDLIBS`,
    `PKG_CONFIG`, `PKG_CONFIG_PATH`, `CPATH`, `CPLUS_INCLUDE_PATH` and `LIBRARY_PATH`. All of it hashed once
    (`LC_ALL=C`).
  - `kiwami/tests/ui-objects.passed` holds the key and the date. A run on this machine's `g++` removes it when its builds
    start, and writes it (to `.new`, then renamed) once everything passed.
  - `--if-changed`: with the same key in the record, it prints `ui-objects: skipped, nothing it reads has changed since it
    passed on <date>` and exits 0. Without the option it always runs in full. `--key` prints the key.
  - The test for the three libraries moves in from `ci.sh` (`ui-objects: skipped, no freetype2, libdrm or zlib`).
  - `ci.sh` calls it with `--if-changed`, or in full with `--full` (its first option).
- **Tests**: `ui-objects-record.sh`, in a copy of `ui/` and the script, in seconds: the key is the same twice, and
  with what `make clean` removes lying in `ui/` (a stray object it doesn't know counts as an input: the check runs
  again); it differs after a change in a `.cpp`, a header, `ui/Makefile`, the script, `CXXFLAGS`, and with a file
  added or removed; it doesn't after one in `ui/tests/` or `ui/assets/`. With the key in the record, `--if-changed`
  skips. With `CXX=false` and a source changed, it tries, fails and removes the record; the source put back, it isn't
  skipped. Then the real one, once on `g++` and once on `output/rgds-plus`'s toolchain, side by side, timed;
  `--if-changed` after it skips.
- **Commit**: `Faster checks: the identity check overlaps its builds, and is skipped when nothing changed`

### 4. The checks run side by side

- **Files**: `kiwami/tests/run-checks.sh`, `kiwami/tests/run-checks-test.sh` (new); `kiwami/tests/ci.sh`,
  `kiwami/tests/tailscale-helper.sh` (changed); `CLAUDE.md`, `docs/FORK.md`, `.claude/agents/banana-reviewer.md`,
  `.workspace/ideas.md` (changed)
- **Change**:
  - `run-checks.sh [-j <n>] [-v]` reads the checks from its input, a line each: `<name><tab><command>`. In order it:
    1. makes `kci.XXXXXX` in `TMPDIR`, and keeps the list there; unsets `OUT`, which would send several checks to
       one folder; exports `KIWAMI_JOBS`;
    2. gives the numbers to `xargs -P <n>`, which starts `setsid sh run-checks.sh --one <number>` for each: the wrapper
       writes its pid, runs the command with `TMPDIR=<run>/<number>`, no input and its output in `<number>.log`, writes
       the time and the exit code, and prints the check's line;
    3. at the end reads each number's exit code: a missing one is `didn't finish`. It prints the failed ones' outputs (with
       `-v`, all of them), the lines with `skipped` in them, and the totals.

    `xargs` runs in the background with `wait`, so a signal is handled at once: it is stopped first, then each unfinished
    check's process group gets SIGTERM, twice, so that the scripts' own clean-up runs, then SIGKILL.
  - `ci.sh [-j <n>] [--full] [-v] <buildroot dir>`: checks its arguments, runs `make -s -C ui kiwami-c` once (several checks
    link its objects; if it fails, `ci.sh` stops there), and pipes the list to the runner. The comment that explains
    each check stays above its line. The longest are first:

    | | Checks |
    |---|---|
    | 1 | `ui-objects` |
    | 2 to 8 | `gbpk-roms-madeup`, `tailscale-helper`, `sync-times`, `board rgds`, `board rgds_plus`, `board universal`, `aria-ui` |
    | 9 to 20 | `romm-installs`, `romm-lookup`, `romm-list`, `gbpk-roms`, `gbpk-ui`, `romm-bios`, `romm-incremental`, `romm-hash`, `romm-bios-ui`, `tailscale-ui`, `ra-ui`, `glsl-shaders` |
    | 21 to 27 | `units gbpk`, `units aria`, `units main`, `units statusbar`, `units panelstatus`, `units clocks`, `board --serial` |
    | the rest | the six other `*-ui` tests, `retroarch-pin --self-test`, `build-mode`, `post-build-test`, `gbpk-data`, `aria-definition`, `aria-rules`, `image-compare`, `deps-audit`, `glsl-precision`, `core-overrides`, `coreopts`, `ra-keychain`, `clocks`, `sources`, `fake-romm-port`, `ui-objects-record`, `run-checks-test` |

    A test that needs `ui/banana-ui`, `glslangValidator`, or `cc` and `readelf` is listed as an `echo` of today's
    `skipped` line when that is missing.
    `gbpk-roms` gets `GBPK_ROMS_OUT=$TMPDIR/pictures`: its own default is in `ui/tests/out/`, which `ui/tests/run.sh`
    deletes when it starts. The pictures for looking at come from running it by hand, as before.
  - `tailscale-helper.sh`: a socket path over 107 characters fails with `TMPDIR is too long`.
  - `CLAUDE.md` (*Things that go wrong in the fork*): only `ui/tests/run.sh` takes about a quarter of an hour; `ci.sh`'s
    times, its options, and that it needs no `TMPDIR` of its own. `docs/FORK.md` (`:143`): how it runs, its options, how a
    check is added. The reviewer: the same, and that its fresh worktree runs the identity check in full. `ideas.md`:
    *The fork's checks, faster* goes, *Faster reviews* no longer points to it, and the shared `banana-sync` build for
    the seven sync tests is kept there as an idea.
- **Tests**: `run-checks-test.sh`, on made-up checks, in seconds: everything passes, exit 0, the folder removed; one that
  fails, one that kills itself, one whose wrapper is killed: exit 1, each named with its output, the folder kept; a
  `skipped` line in the totals; `-v`; with `-j 2`, six checks that each note who is running never see more than two, and
  see two; each `TMPDIR` its own and empty; SIGTERM with two checks running, each with a background server: exit 130,
  no process left, a check still waiting never started. `ci.sh`: no folder, `-j 0` and an unknown option exit 2. Then
  `ci.sh -v .buildroot`, twice (the second skips the identity check), its result lines against step 2's.
- **Commit**: `Faster checks: ci.sh runs its checks side by side`

### 5. Final check

- `kiwami/tests/ci.sh .buildroot`, timed (A11, A12): with `--full`; three times in a row; two at once; and once beside
  `ui/tests/run.sh`.
- `make test`'s other scripts, `make -C ui`, and `make -C system/bananad CFLAGS="-O2 -Werror"`: the first two after
  `ui/tests/run.sh`, whose binary they replace.
- `synctimes-units` 300 times, 16 at a time.
- The old `ci.sh` (`git show a944271d:kiwami/tests/ci.sh`): every check of it is in the list, read side by side (A1).
- `git diff --stat kiwami...HEAD` has no upstream file, and `git grep -n 'kiwami:'` the same hooks as before. No renders
  are compared: nothing of banana-ui changes but a comment in `kiwami.mk`.
- `kiwami/DEPENDENCIES.md`: nothing added. `kiwami/CHANGELOG.md`: nothing, since no user of the image notices.
- `docs/FORK.md`, `CLAUDE.md`, the reviewer and the skills say how it is now (`git grep -n 'ci\.sh'`).
- Work found along the way: listed for the user, and an issue or an idea kept for each, as they chose.
- Every acceptance criterion is met by a test that passed, and the times are noted below.
- This plan's Status is `done`.

The outcome, 26 December 2026, on the code of `9ccd4be7` (16 threads, 8 checks at once; it was 627 s before):

| Run of `ci.sh` | Time | Outcome |
|---|---|---|
| alone, `--full` | 183 s | 50 checks passed |
| alone, twice more, the identity check skipped | 74 s, 74 s | 50 passed each time |
| two at once in this checkout, both with the identity check | 291 s, 287 s | 50 passed in each |
| `--full`, wholly beside `ui/tests/run.sh` | 177 s | 50 passed |
| in full, every script of the fork on dash, in a clone | 185 s | 50 passed |

- The first six runs of the final check each failed one check, `tailscale-helper`: they were given a `TMPDIR` so long that
  its socket's path had more than 107 characters, as its message said. The runs above have a shorter one.
- `ui/tests/run.sh` passed (906 s), and so did `bshare-test.sh`, `fetch-test.sh`, the randomizer's and Activity's tests,
  `make -C ui`, `make -C system/bananad CFLAGS="-O2 -Werror"`, and `synctimes-units` 300 times, 16 at a time.
- Every check of the old `ci.sh` is in the list, and its result lines are in the new one's output (A1). No upstream file
  changed, and the hooks are the same.
- An interrupted `ci.sh` exits 130 in about a second and leaves no process (A6), on bash and on dash. On dash, the
  Tailscale helper's stand-in `logger` can take up to a second more to end by itself.
- Found along the way: Ctrl-C on `ui-objects.sh` by hand on dash, kept in `.workspace/ideas.md`, as is the one `banana-sync`
  for the sync tests.

## Automated tests

| Test | Where | What it checks | Criteria |
|---|---|---|---|
| Result lines, old and new | steps 2, 4 and 5 | nothing lost in the move | A1, A13 |
| `run-checks-test.sh` | `kiwami/tests/`, in `ci.sh` | the verdict, the number at once, the output, the folders, the interrupt | A2, A3, A4, A5, A6 |
| `ci.sh`'s arguments | `run-checks-test.sh` | the usage and exit 2 | A3 |
| `ui-objects-record.sh` | `kiwami/tests/`, in `ci.sh` | what changes the key, the skip, the record gone after a failure | A7, A8 |
| `ui-objects.sh`, then `--if-changed` | steps 3 and 5 | the real pass is recorded, then skipped; `--full` runs it | A7, A8 |
| `synctimes-units` | `sync-times.sh`; 300 times by hand | a phase that starts late | A9 |
| `fake-romm-port.py --self-test` | `kiwami/tests/`, in `ci.sh` | eight at once, eight ports, each answering | A10 |
| The whole `ci.sh`, repeated | step 5 | the times; alone, two at once, beside `ui/tests/run.sh` | A11, A12 |

## Manual tests

None: nothing of the image changes, so there is nothing to see on the handheld.

## Deviations

Where the implementation turned out different from this plan, why, and what changed (dated).

- **26 December 2026, step 3**: `ui-objects.sh <output dir>` failed already before this feature, at the link. Upstream's
  `banana-ui.mk` has passed `CC` and `CFLAGS` since 12 November, for rcheevos' C, and the check's copy of its command
  didn't, so that C was built with the host's `cc`. `ci.sh` only runs the check on the host's `g++`, so nobody saw it.
  Step 3's test needs that run, so its commit passes both (agreed with the user).
- **26 December 2026, step 3**: the key also has `C_INCLUDE_PATH` (the vendored C is compiled as C) and `KIWAMI_SERIAL`
  (with it, no objects are built), which the plan's list left out (agreed with the user).
- **26 December 2026, after the review**: the scripts were run on dash after all (*Risks*), from the distribution's
  package unpacked in a temporary folder. The review had found that an interrupted run there didn't stop its checks.

## Progress

A step is marked done in its own commit, so the commit column holds the subject (a commit can't carry its own hash).
The agent's reviews, after the last step that changes code, are in `review.md`.

| Step | Status | Commit |
|---|---|---|
| 1. Tests that a busy computer can fail | done | `Faster checks: tests that a busy computer could fail` |
| 2. The checks written into ci.sh, in scripts of their own | done | `Faster checks: the checks written into ci.sh are scripts of their own` |
| 3. The identity check overlaps its builds, and can be skipped | done | `Faster checks: the identity check overlaps its builds, and is skipped when nothing changed` |
| 4. The checks run side by side | done | `Faster checks: ci.sh runs its checks side by side` |
| 5. Final check | done | `Faster checks: the final check done` |
