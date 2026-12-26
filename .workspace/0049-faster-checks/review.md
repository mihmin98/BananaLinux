# 0049 Faster checks: reviews

## Round 1: changes needed

26 December 2026, `3776da35`

**Checks**: `ci.sh -v` passed beside `ui/tests/run.sh` (50 checks, 195 s, the identity check in full) · `ci.sh` again after an interrupted run, in full, passed (187 s) · `ci.sh` with nothing changed passed (81 s, the identity check skipped, its date given) · `ui/tests/run.sh`, `bshare-test.sh` and `fetch-test.sh` passed (skipped: no 7zz, no Romhost, no real RomM, no Grout, no GBA ROMs, no root) · `synctimes-units` 300 times, 16 at a time, passed · `sh -n` passed on the changed scripts · `shellcheck` as `ci.yml` calls it warns about seven of the changed scripts (`ci.yml` doesn't run it on `kiwami/`; all but one of the warnings are on lines the branch didn't write, and that one, in `units.sh`, is on a line moved as it was) · bananad and store not touched

Ctrl-C in a terminal, which `run-checks-test.sh` doesn't cover (it sends TERM and HUP), was tried by hand: on a made-up list with a check that ignores TERM (130 after 3.3 s), and on the real `ci.sh --full` 9 s in (130 after 1.1 s). Neither left a process of its checks, and the second left no record of the identity check.

The old `ci.sh` was compared with the new list and scripts line by line: no check is lost.

**Must fix**

1. `kiwami/tests/run-checks.sh:57,70,74`: `kill -0 -- "-$g"`, `kill -TERM -- "-$g"` and `kill -KILL -- "-$g"` don't work in dash, whose built-in `kill` takes the `--` for a process number (`kill: Illegal number: -`). `unfinished()` then finds nothing, and no check's process group is stopped. Only what has the run's folder in its command line goes, by the `pkill`. This goes wrong when a run is interrupted where `sh` is dash (Debian, Ubuntu, the runner in `ci.yml`), so A6 isn't met there. On this computer `sh` is bash and it works. The plan says the scripts weren't run on dash.
   `kiwami/tests/run-checks-test.sh:83` has the same `kill -0 --`, so there it always takes the group for gone. Run with dash, the test said `all 74 checks passed` and left four checks running, each wrapper with its `sleep 300`.
   Without the `--` (`kill -TERM "-$g"`) it works in both shells. Tried on a copy: with only the test changed, it fails on dash with `TERM: a check's processes are still there`; with both changed, it passes on dash and on bash.
   *Done*: the `--` is gone from all four, with a comment why. Reproduced first on dash 0.5.13.5 (four processes left, the
   test passing); with the test alone corrected it fails there, with both it passes and leaves none, on dash and on bash.
   Then the whole `ci.sh --full`, every one of the fork's scripts on dash, to look for more of its kind: all 50 passed, and
   Ctrl-C 14 s in left no process.

**Notes**

1. `kiwami/tests/gbpk-roms.sh:129` ("as ci.sh builds them") and `kiwami/tests/aria-units.cpp:8` ("the sources ci.sh lists"): those compiler lines are in `units.sh` now. Someone following the second to build the test by hand finds no such list in `ci.sh`. The branch corrected the same reference in `GB-POKEMON.md`, `DEPENDENCIES.md` and `kiwami.mk`.
   *Done*: both, and the others left of the same kind: the heads of the six unit tests, `gbpk-roms.sh`'s and
   `retroarch-pin.sh`'s, and `kiwami/configure.sh`.

**Not checked**: `ui-objects.sh <output dir>` with a target toolchain (a fresh worktree has no output; the command it copies was compared with `banana-ui.mk` by reading). The whole `ci.sh` on dash: only the runner and its test were run there, and the other scripts in `kiwami/tests/` parsed. A11's times with nothing else running, since `ui/tests/run.sh` ran beside every run here. Three runs in a row alone, and two at once in one checkout (A12). The old `ci.sh` wasn't run again to compare its output.
