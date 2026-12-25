# <NNNN> <Feature>: plan

Issue: #<N> · Branch: `k/<NNNN>-<name>` · Investigation: [investigation.md](investigation.md) · Status: draft | approved | done

## Summary

What the feature does once done, and the approach chosen in the investigation, in a few lines.

## Acceptance criteria

What has to be true when the feature is done, each one checked by an automated test or a manual test below.

- **A1**: given ..., when ..., then ...

## Risks

What could break and what guards it: the tests that cover it, or why a risk no test covers is acceptable. Performance
and footprint, and conflicts with upstream, always get a line.

## Mockups

For a feature with screens: the files in `mockups/`, and what the user picked. Otherwise "n/a".

## Steps

Each step is one commit, and leaves the tree building and `make test` passing.

### 1. <Step>

- **Files**: `path` (new | hook | changed)
- **Change**: exactly what is added or changed, and why.
- **Tests**: the automated tests added or run for this step.
- **Commit**: the subject line it will have.

### N. Final check

- `make test`, `make -C ui`, `make -C system/bananad CFLAGS="-O2 -Werror"`, `kiwami/tests/ci.sh .buildroot`.
- The fork's tests in `kiwami/tests/`.
- The hooks: `git diff --stat main...HEAD` and `git grep -n 'kiwami:'` (the commands in `docs/FORK.md`) agree, and
  list only the hooks this feature meant to add.
- With the fork's options off, `make test`'s renders in `ui/tests/out/` match `main`'s.
- `kiwami/DEPENDENCIES.md` lists every dependency the feature adds or bumps, with its version.
- `docs/FORK.md`, `docs/ARCHITECTURE.md`, `CLAUDE.md` updated where the feature changes what they describe.
- The manual tests below each have an honest outcome; what isn't `passed` is on the list *What still needs real use on
  the handheld* (`.workspace/ideas.md` until it is an issue).
- `kiwami/CHANGELOG.md` has what a user of the image notices.
- Work found along the way: listed for the user, and an issue or an idea kept for each, as they chose.
- Every acceptance criterion is met: each is listed by at least one automated or manual test, and those passed, or are
  on that list.
- This plan's Status is `done`.

## Automated tests

| Test | Where | What it checks | Criteria |
|---|---|---|---|
| | `kiwami/tests/...` | | A1 |

## Manual tests

On the device, for what headless tests can't reach. Logs are fetched over SSH/SFTP (Settings > Network > SSH) or from
the card on a computer (`banana/logs/` on the card is `/data/banana/logs/` on the device). Outcomes: `not run`, `passed`
(run as written, with what showed it), `quick check` (only looked at), `failed`, `skipped` (why).

| # | Board | Steps | Expected | Logs to collect | Criteria | Outcome |
|---|---|---|---|---|---|---|
| M1 | rgds / rgds-plus | | | `/data/banana/logs/...` | A1 | not run |

Notes from the runs (what the logs showed, what was fixed):

## Deviations

Where the implementation turned out different from this plan, why, and what changed (dated).

## Progress

A step is marked done in its own commit, so the commit column holds the subject (a commit can't carry its own hash).
The agent's reviews, after the last step that changes code, are in `review.md`.

| Step | Status | Commit |
|---|---|---|
| 1. <Step> | todo | |
| N. Final check | todo | |
