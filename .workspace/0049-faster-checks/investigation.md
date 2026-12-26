# 0049 Faster checks: investigation

Issue: #49 · Branch: `k/0049-faster-checks` · Status: refined · Confidence: 96% (proceed)

## The request

`kiwami/tests/ci.sh` takes 10 and a half minutes, mostly because it runs its checks one after another. It should take
a few, with every check still run or, for one of them, known to have passed on the same inputs. From
`.workspace/ideas.md`, *The fork's checks, faster*.

Decided while discussing the request:

- **`ci.sh` only.** `ui/tests/run.sh` and the rules for reviews (*Faster reviews* in `ideas.md`) stay for later.
- **Fast alone, reliable beside others**: a review runs `ui/tests/run.sh` next to it.
- **Half the threads by default**, and the number can be set.
- **The identity check (`ui-objects.sh`) is skipped when nothing it reads has changed since it last passed**, with an
  option to run it anyway. This replaces 0026's decision to run it in full every time.
- **A time for each check** in the output. **The two kinds of load-sensitive test found are fixed**, not run again.
- Left out: running only chosen checks, and one `banana-sync` build shared by the sync tests (*Suggestions*).

## Oversights in the requirements

1. **Running side by side isn't enough.** `ui-objects.sh` takes 183 s, most of it one `g++` call that compiles all of
   banana-ui on one core (158 s, measured under load). The whole can't be faster than that while the check runs in full.
   *Decided*: skipped on unchanged inputs; when it does run, its two builds overlap.

2. **Where the "it passed" record lives decides what a review proves.** Shared between worktrees, the reviewer would
   rely on the author's pass. *Decided*: in the checkout, in a file git ignores. A review's fresh worktree has none, so
   it runs the check in full.

3. **Reviews of the menu don't get shorter.** They wait for `ui/tests/run.sh` (about 14 minutes). *Decided*: accepted;
   this helps the steps, the final check, and reviews that leave the menu out.

4. **`ci.sh` stops at the first failure today** (`set -e`), so a second failure shows only on the next run. *Decided*:
   every check runs, and any failure fails the whole.

5. **Fixed folder names.** The `*-ui.sh` tests and the boards' configurations write to `${TMPDIR:-/tmp}/kiwami-<name>`,
   so two runs with one `TMPDIR` overwrite each other. *Decided*: a new folder for each run with one inside for each
   check, removed when everything passes, kept and named when something fails. A script run by hand works as today.

6. **Those folders' names matter.** Two checks failed in the trial only because of the folder they were given, alone as
   well as side by side:
   - `ra-keychain.sh` puts its folder's path into a script and then checks that `ra-keychain` isn't in it, so the path
     mustn't contain the check's name;
   - `tailscale-helper.sh`'s stand-in binds a Unix socket under its folder, and such a path has a limit of 108 bytes.

   *Proposed*: numbered folders (`<run>/07`), not named after the check.

7. **Skipped parts are easy to miss** in several hundred lines (676 in the run measured). *Decided*: one line per
   check, the whole output of those that failed, and a summary that lists what was skipped. An option prints the
   outputs of passed checks too.

## Suggestions

- **One `banana-sync` for the seven sync tests.** `romm-bios`, `romm-hash`, `romm-incremental`, `romm-installs`,
  `romm-list`, `romm-lookup` and `sync-times` each compile it from the same sources: 16 s of the 18 to 33 s each takes.
  *Decided*: out of scope. It is the next thing to do if a run without the identity check is still too slow.
- **Running only named checks**, for use during a step. *Decided*: out of scope; each script still runs by hand.

## Current state

`ci.sh` is 467 lines of `sh` with `set -e`. It calls 28 scripts, and has other checks written into it.

Measured on 25 December 2026 (Ryzen 7 7700X, 16 threads, `kiwami` at `a944271d`, banana-ui built):

| Run | Time | Notes |
|---|---|---|
| `ci.sh` as it is | 627 s | passed; average load 1.9 |
| The same checks, 16 at once | 205 s | `ui-objects.sh` alone 205 s; the others had ended after about 63 s |
| Two copies at once, 8 jobs each, without `ui-objects.sh` | 107 s each | stands for a busy computer; one failure (below) |

One after another, the longest are:

| Check | Time |
|---|---|
| `ui-objects.sh` | 183 s |
| `gbpk-roms.sh`: on the user's ROMs, then twice on made-up folders | 20 + 19 + 19 s |
| `tailscale-helper.sh` | 37 s |
| `sync-times.sh` | 33 s |
| The boards' configurations and `retroarch-pin.sh` | about 32 s |
| `aria-ui.sh` | 30 s |
| `romm-installs.sh`, `romm-lookup.sh`, `romm-list.sh` | 26, 24, 22 s |
| The unit tests in `ci.sh` (`:36-96`) | about 25 s |
| `gbpk-ui.sh`, `romm-bios.sh`, `romm-incremental.sh`, `romm-hash.sh` | 18 to 20 s each |
| `romm-bios-ui.sh`, `tailscale-ui.sh`, `ra-ui.sh`, `glsl-shaders.sh` | 10 to 17 s each |

**What depends on what.** Little does:

- `make -C ui kiwami-c` (`ci.sh:36`) builds objects that the unit tests and `gbpk-roms.sh` link. `gbpk-roms.sh:131` runs
  it too, so it has to be done before anything runs side by side.
- `retroarch-pin.sh` reads the three outputs the boards' loop configures (`ci.sh:445-467`).
- The `*-ui.sh` tests need `ui/banana-ui`, and are skipped without it.
- `gbpk-roms.sh:139` writes pictures to `ui/tests/out/gbpk-roms/`, which `ui/tests/run.sh:41` deletes when it starts.
  `ci.sh` runs that script several times, so side by side they would write to it together. `GBPK_ROMS_OUT` moves it.

Every other script already works in a folder from `mktemp`, `$OUT` or `$TMPDIR`. No server has a fixed port, and the
`pkill` and `pgrep` calls in `tailscale-helper.sh` name their own folder.

**Tests that a busy computer can fail**

- `synctimes-units.cpp:81` failed in the two-copies run, and once in 200 runs with 16 at a time (never in 40 alone).
  It expects the sync's start and its first phase's start to be the same millisecond, but `synctimes.h` reads the clock
  once in `start()` and again in `seen()`. The code is right; the test is too strict.
- `romm-bios`, `romm-hash`, `romm-incremental`, `romm-installs`, `romm-lookup` and `sync-times` find a free port, close
  it, and start upstream's `fake-romm.py` on it a moment later. Another test can take the port in between, and the
  wait for the server would then be answered by the other test's server. Not seen happening. `fake-romm.py:69` takes
  only a port number and is upstream's, so the fix belongs in the fork's scripts.
- Worth watching, though none failed for the load: `ra-ui.sh:374`'s frame time under a millisecond and
  `tailscale-icon-ui.sh:63`'s shots within one minute (both passed three times), and `tailscale-helper.sh`'s overlapping
  switches (passed twice; the third run failed for its folder's path).

**The identity check** (`ui-objects.sh`) copies `ui/` without its tests and assets, builds it with one call, then from
objects, compares the two, and checks what a change rebuilds. It uses one folder for both builds in case paths end up in
the binary. They don't: two object builds in folders with names of different lengths were identical, with no path
inside. So the single call can run beside the rest.

Upstream has no `kiwami/`: `ci.sh` is all the fork's. The one hook is the step in `.github/workflows/ci.yml:128-129`,
which calls `ci.sh <buildroot>`. This fork doesn't use GitHub's CI, but the call has to keep working.

## What has to change

- **`kiwami/tests/ci.sh`**: the list of checks and what runs them. `ci.sh <buildroot dir>` stays the way to call it,
  with options for the number at once, the identity check in full, and the outputs of passed checks.
- **New scripts in `kiwami/tests/`** for the checks written into `ci.sh`, moved as they are: the unit tests, the Game
  Boy Pokémon data, the ROM check on made-up folders, `post-build.sh`'s checks, and the boards with `retroarch-pin.sh`.
- **`kiwami/tests/ui-objects.sh`**: the two builds overlapping, and the record of its last pass. The record is a hash of
  everything it reads: the contents of `ui/`'s files but its tests and assets, the script itself, the versions of the
  compiler, linker, make and the three libraries, and the variables that change the build (`CXX`, `CXXFLAGS`, `LDFLAGS`).
- **`kiwami/tests/synctimes-units.cpp`** and the six scripts that pick a port.
- **`.gitignore`**: upstream's file, so the record should sit where an existing rule covers it (`*.o`, `__pycache__/`,
  `/ui/tests/out/`, `/output/`), or in a folder with a `.gitignore` of its own under `kiwami/tests/`.
- **Documents**: `CLAUDE.md` (*Things that go wrong in the fork*: ten to fifteen minutes, a `TMPDIR` of its own),
  `docs/FORK.md` (its `ui-objects.sh` lines), `.claude/agents/banana-reviewer.md` (the times and fixed names).
- **`.workspace/ideas.md`**: *The fork's checks, faster* leaves it, and *Faster reviews* no longer points to it.

No setting, package or file of the image changes, so there is nothing for `kiwami/CHANGELOG.md`.

## Options

1. **`sh` and `xargs -P`** (recommended). A small wrapper runs one check, keeps its output, time and exit code;
   `xargs` keeps the number at once. The trial worked this way in about ten lines. No new dependency, and the same
   language as the rest.
2. **`make -j` with a makefile of checks.** Handles order and grouped output by itself. But its job settings reach the
   makes inside the checks (Buildroot's, banana-ui's), and `ui-objects.sh` tests exactly that behaviour.
3. **A Python runner.** Easiest to extend, and Python is already needed. More code for what `xargs` does here.
4. **GNU parallel.** Does all of it, but it is a new dependency.

In all of them the longest checks start first. The boards could also be split into one check each: together they were
the longest after `ui-objects.sh` in the trial (59 s).

**Expected**, at half the threads: one to two minutes when the identity check is skipped, about three when it runs. The
second is an estimate, since the overlapped builds weren't timed as a whole.

## Risks

- **A check lost in the move** from `ci.sh` to scripts. The output of the old and new `ci.sh`, sorted by check, has to
  hold the same result lines.
- **A failure that doesn't fail the whole.** The runner needs a test of its own: a check that fails, one that is killed,
  one that is skipped.
- **A record that is too generous**: something the build reads but the hash leaves out. The hash takes whole folders
  rather than a list of files, and reviews and `--full` runs don't use it.
- **New flaky tests.** Three side-by-side runs aren't proof. The finished version has to pass several times, one of them
  beside `ui/tests/run.sh`, which wasn't tried here.
- **An interrupted run** leaving stand-in servers behind: the runner has to stop its checks when it is stopped.
- **Conflicts with upstream**: none expected, since no upstream file has to change.
- **Boards, panels, the device, sleep, footprint**: not touched.

## Testing

Everything can be tested on the computer; nothing needs the handheld.

- The runner on made-up checks: a failure, a killed one, a skipped one, the number at once, the folder kept or removed.
- The record: skipped on the same inputs; run in full after a change in `ui/src`, a makefile or `CXXFLAGS`, with the
  option, and after a failed run.
- `synctimes-units` a few hundred times under load. A port taken on purpose between the choice and the server's start.
- The whole: times before and after, several runs alone, two at once, and one beside `ui/tests/run.sh`.

**The checklist's other rows**

| Area | |
|---|---|
| Upstream and the fork's rules | only the fork's files; the hook in `ci.yml` stays as it is |
| Existing behaviour | callers: `ci.yml`, the skills and the reviewer, all as `ci.sh <buildroot>`, which stays |
| Both boards, both panels | n/a: the tests keep running both sizes, and all three boards are still configured |
| Sleep, boot, updates, the card, games | n/a: nothing of the image changes |
| Dependencies | none added |
| Errors and edge cases | a missing `ui/banana-ui`, tool or ROM: skipped as today, now listed at the end |
| Security | n/a: the stand-in servers listen on 127.0.0.1, as today |

## Open questions

1. What does the feature cover? `ci.sh` only.
2. How is it used? Alone and beside other suites; half the threads by default.
3. The identity check? Skipped when its inputs are unchanged; the record stays in the checkout.
4. Which additions? The time of each check. Not the shared `banana-sync`, nor running chosen checks.
5. The load-sensitive tests? Both fixed here.
6. The run's folder and the output? Kept only on failure; a summary, with full output for failures.

None left open. The way of running (option 1) and the numbered folders are proposals for the plan to confirm.
