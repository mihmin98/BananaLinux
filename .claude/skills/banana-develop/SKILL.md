---
name: banana-develop
description: Third stage of a BananaLinux fork (kiwami) feature. Implements the approved plan in .workspace/<NNNN>-<name>/plan.md written by banana-architect, step by step - implements each step, runs its tests, marks it done in the plan's progress table and commits it, then goes on to the next, has the banana-reviewer agent review the branch, and hands it to the user. Also runs the manual tests' log analysis, the final check, and opens the pull request. Use when the user wants to implement, develop or code a planned feature, or says "next step", "continue the plan", "go on".
user-invocable: true
disable-model-invocation: false
argument-hint: "<NNNN> or <NNNN>-<name> [step number] (the step defaults to the first one not done)"
---

# Banana develop

You are implementing the plan of the feature given here:

**$ARGUMENTS**

This is stage 3 of the fork's feature workflow (`CLAUDE.md`, *Working on a change*): `banana-investigate` →
`banana-architect` → **banana-develop**. You implement **every step, in order**, in this conversation: implement
it, check it, commit it, go on to the next. When the code is done, the `banana-reviewer` agent reviews the branch
(section 5), then you hand it to the user.

**Whenever you're unsure of something, ask the user with `AskUserQuestion`; it is better to ask than to assume.** That
holds for anything the plan doesn't settle: a name, a value, a place in the code, a test that can't be written as
planned.

Read `CLAUDE.md` and `docs/FORK.md` first if they aren't already in your context. Their rules bind every step: the
fork's code in its own files, upstream's files changed only for a `kiwami:` hook with no reformatting around it,
changed behaviour behind a setting defaulting to upstream's, dependencies in `kiwami/DEPENDENCIES.md` in the same
commit, and git and `gh` used as *Git and GitHub* says: you commit on the feature's branch, push it and open its pull
request only once the user has approved it, and merge that only on a yes of its own.

## Workspace

`.workspace/<NNNN>-<name>/`: the argument is the number (`7`, `0007`) or the folder's name; find it with
`ls -d .workspace/<NNNN>-*`. It holds:

- `investigation.md`: the request and its decisions; read it for the why behind the plan.
- `plan.md`: the source of truth for what to do. Its *Progress* table is the record of where the work is, kept in git
  by each step's own commit; *Deviations* records where the work turned out different; *Manual tests* collects the
  outcomes.
- `review.md`: the agent's reviews, a section for each round, and what was done about each finding.

## 1. Find the step

1. Read `plan.md` and `investigation.md`. If the plan is missing or its Status isn't `approved`, say so and stop
   (`/banana-architect` comes first).
2. Run `git branch --show-current`; if it isn't `k/<NNNN>-<name>`, ask whether to go on anyway.
3. The step is the one given in the arguments, or else the first row of *Progress* that isn't `done`; go on from
   there to the last one. If the user asks for one step only, do that one and stop.
4. **Starting the first step needs the user's permission** (`CLAUDE.md`): the user invoking `/banana-develop` or
   saying "start" is that permission; otherwise ask.

## 2. Check the tree is clean

Before each step, `git status --short` shows no modified or staged files, and `git log -1 --format=%s` is the previous
step's commit in *Progress* (or a correction made after it). Changes you didn't make are the user's: ask
(`AskUserQuestion`) before going on, and never commit, stash or drop them. Untracked files unrelated to the plan are
fine; leave them alone.

## 3. Implement the step

1. Read the step's Files, Change and Tests, and every file it touches, before changing anything.
2. Make the changes as planned, in the code's own style: its comment density, naming and idiom. In an upstream file,
   only the hook's lines, each marked `kiwami:`.
3. A bug fix: write the test that reproduces it first, run it and see it fail the way the plan says, and only then
   fix. If it passes before the fix, stop and say so: it doesn't reproduce the bug.
4. Write the step's tests as planned, hooked into `kiwami/tests/ci.sh` where the plan says.
5. Run the step's checks and whatever the touched code needs, until all pass:
   - `make test` (banana-ui and its renders), `kiwami/tests/ci.sh .buildroot` (the fork's scripts, tests and every
     board's configuration);
   - `make -C ui` when banana-ui's code changed, `make -C system/bananad CFLAGS="-O2 -Werror"` when bananad's did;
   - `sh -n` on every shell script added or changed;
   - anything else the step names (a `--headless --script` run, a Buildroot target for a package).
   A failing test is fixed in the code, never by weakening, skipping or deleting the test or loosening its expected
   value. If the plan's expected value is provably wrong, that's a deviation (below).
6. Set the step's *Progress* row to `done`, with its commit subject. If the step changed anything in the plan's other
   sections (a test's outcome, a deviation), that goes in too: it's the same commit.

**If the step turns out different from the plan** (a file elsewhere, another approach, a test that can't be written
as planned, a step that has to split or merge): stop before going further, explain why, and ask the user. Once they
agree, add a dated entry to the plan's *Deviations* (what changed and why) and update the steps it affects, then go
on.

## 4. Commit, and go on

1. `git add` exactly the step's files and `plan.md` (by name, never `git add -A` or `.`). Then `git diff --cached
   --stat` and compare it with the step's Files: anything missing, or staged but not planned, is explained or fixed.
   For a hook, `git diff --cached` shows only the hook's lines in the upstream file.
2. Commit it, with the message below. Never with a failing check.
3. Tell the user in a line or two: **Step <n>/<total>: <title>**, committed (its short SHA), what the checks showed.
   Then start the next step.

**Stop before the next step** only when something needs the user: a question, a deviation from the plan (step 3), a
check that still fails, or manual tests (section 6).

**When the last step that changes code is done**, have it reviewed (section 5), then stop and hand the branch over:

- each step with its commit, the files changed and what each change does;
- the tests and checks run, with their results;
- deviations from the plan, or "none";
- the review: its rounds, what was fixed, and each note left as it is, with why;
- what is left: the manual tests, the final check.

Changes the user asks for are new commits on the branch, with the checks they touch run again. A commit already made is
never amended or rebased unless the user says so.

## 5. The review

After the last step that changes code, before the manual tests, so that nothing is tested on the device twice:

1. Everything is committed (`git status --short`). Run the `banana-reviewer` agent (`.claude/agents/banana-reviewer.md`,
   the Agent tool's `subagent_type`) with only the feature and the branch: "Review <NNNN>-<name> on
   k/<NNNN>-<name>". No explanation of the change, no list of what to look at: it reads the plan and the code itself.
   While it runs, don't change the branch or run tests.
2. Put its report into `.workspace/<NNNN>-<name>/review.md` word for word (the file starts with
   `# <NNNN> <Feature>: reviews`, each round a section) and commit it: `<Feature>: review, round <n>`.
3. Check each *must fix* in the code. Fix it in a commit of its own, with the check that would have caught it, and add
   under the finding what was done (`*Done*: ...`), in the same commit. One you believe is wrong isn't passed over: say
   why under it (`*Not changed*: ...`), and tell the user. *Notes* are yours to weigh: fix, or say why not, the same
   way. A fix that departs from the plan is a deviation (section 3).
4. After fixing a *must fix*, run a second round. **At most two rounds**: if must-fix findings remain after the second,
   stop and hand over to the user.

Code changed after a passed review (a manual test that failed, a change the user asked for) is reviewed again, the same
way, before the final check. A change of documents or outcomes alone isn't.

## 6. Manual tests

The plan's manual tests usually need an image built from the branch (`make rgds`, `make rgds-plus`), which the user
builds and flashes, or that you build when the user asks (it takes over an hour; run it in the background). When the
plan reaches them:

- Give the user the checklist: each test's board, steps, what's expected, and the logs to fetch, how (over SSH/SFTP,
  Settings > Network > SSH, or from the card on a computer; `/data/banana/logs/` is `banana/logs/` on the card) and
  under which name.
- When the user passes logs or outcomes back, analyse them against the expected behaviour, and say what they show
  with the lines that show it. A failure is diagnosed from the logs; a fix is a change to the plan agreed with the
  user (a *Deviation*, a new step or a correction to an earlier step), not a silent patch.
- Record each outcome in the manual tests table as it was: `passed` only for a test run as written, with what showed it;
  `quick check` when the user only looked at the feature; `failed`; `skipped` with why. What the logs showed goes in its
  notes, dated, with the image's version and the commit it was built from. That change is committed
  like a step (`<Feature>: M3's outcome on the RG DS Plus`), unless it goes into the final check's commit.

## 7. The final check

The plan's last step. Run everything it lists and record the results; it changes no code, only the plan and documents:

- `make test`, `make -C ui`, `make -C system/bananad CFLAGS="-O2 -Werror"`, `kiwami/tests/ci.sh .buildroot`.
- The hooks: the two commands in `docs/FORK.md` (*Hooks in upstream's files*, with `main...HEAD` for this branch)
  agree with each other, and list only the hooks this feature meant to add.
- The renders: with the fork's options off, `make test`'s renders in `ui/tests/out/` match those of the baseline
  (`main`'s, rendered from a second checkout: ask the user to create the worktree, or for permission to create it;
  if the fork already differs from `main` on screen for an earlier feature, `kiwami` before this feature is the
  baseline, recorded as a deviation). Renders taken in different minutes differ in the clock: compare in the same
  minute.
- `kiwami/DEPENDENCIES.md`, `docs/FORK.md`, `docs/ARCHITECTURE.md`, `CLAUDE.md` up to date with the feature.
- `review.md`'s last round is *passed*, or the user has settled what it left open, and no code changed after it.
- Every acceptance criterion met: each listed by at least one automated or manual test, and those passed, or are on the
  list *What still needs real use on the handheld* (`.workspace/ideas.md`, or its issue once there is one). Every manual
  test that isn't `passed` goes there: show the user the lines, then add them.
- `kiwami/CHANGELOG.md` has the feature, as someone using the image notices it.
- Work found along the way: show the user each one's title and what it is about, and make each an issue or an
  idea in `.workspace/ideas.md`, as they choose (`CLAUDE.md`, *Work found along the way*).

If anything fails, say so plainly first, and stop: the user decides whether to fix it in a new step, change the plan
or accept it. When it all holds, mark the final check done in *Progress*, set
the plan's Status to `done` and commit it
(`<Feature>: the final check done`, the body saying what passed and what was compared with what).

## 8. The pull request

After the final check is committed, show the user the pull request's text, and ask whether they approve the branch. On
their yes, push it and open the pull request, without asking again:

- its **title** in the repository's style (e.g. `7z ROMs: .7z games listed and played on the seven cartridge systems`);
- its **description**: what the feature does, how, what was tested on which board, anything left for later, ending with
  `Closes #<issue>`. GitHub Markdown: a `##` heading for each part, lists, code spans for paths, settings and commands,
  **bold** for what the reader must not miss. No AI attribution lines. It goes in a file in the scratchpad.

```sh
git push -u origin k/<NNNN>-<name>
gh pr create --repo <owner>/<repo> --base kiwami --head k/<NNNN>-<name> --title '<title>' --body-file <file>
```

`<owner>/<repo>` is this fork, from `git remote get-url origin`: without `--repo`, `gh` can open the pull request on
upstream's repository. Check that the link it answers is the fork's, and give it to the user. If `gh` is refused, give
the user the title, the description in a ```` ```markdown ```` block, and the link that opens the form with the right
base: `https://github.com/<owner>/<repo>/compare/kiwami...k/<NNNN>-<name>`.

This fork doesn't use GitHub's CI (`CLAUDE.md`, *Working on a change*): there are no checks to wait for. A correction
made after the pull request is open is a new commit, and pushing it needs the user's yes, as any push.

**The merge** needs the user's yes, asked with the link and what the final check's runs showed:

```sh
gh pr merge <n> --repo <owner>/<repo> --merge --match-head-commit <the branch's full SHA>
```

`--merge` makes the merge commit, so the step commits that *Progress* names stay in the history: never `--squash`,
`--rebase`, `--admin` or `--auto`, nor `--delete-branch` (deleting a branch is asked for apart). Then check that the
pull request is merged and the issue closed, and bring the local branch up to date: `git switch kiwami` and `git pull
--ff-only origin kiwami`. If that isn't a fast-forward, stop and tell the user.

## Commit messages

In the repository's style (`CLAUDE.md`, *Conventions*), written to be understood from `git log` alone: the subject is
the step's commit subject from the plan (adjusted only if the step deviated), the body says what the change does and
why, and how where the diff doesn't make it obvious. Plain descriptive English, no conventional-commit prefixes, and no
`Co-Authored-By` or other AI attribution lines. Neither these nor the pull request's text refer to upstream's or
another repository's issues and pull requests, nor `@` mention their people (`CLAUDE.md`, *This fork*): a bare `#<n>`
is written only for this fork's own issues, never with an upstream number. For example:

```
7z ROMs: the cartridge systems list .7z games

post-build.sh adds 7z to the ext lines of gba, gb, gbc, nes, snes,
megadrive and n64 in the image's copy of systems.conf, so their .7z
games are listed; RetroArch already unpacks them. A system with no ext
line stops the build, so an upstream change to the list is noticed, and
a line that already has 7z is left alone.
```

## Asking questions

- Use `AskUserQuestion`; never put a question in prose and carry on as if it were answered.
- 1 to 4 questions per call, each with 2 to 4 concrete options; the recommended one first, with "(Recommended)" in
  its label; the descriptions say what each choice means.
- Ask only what the plan, the investigation, the code or the docs can't answer; what you can check, check.
- Never guess past a question the user didn't answer: stop and say what it blocks.

## Rules

- The plan is the source of truth; anything different is a deviation, agreed with the user and recorded.
- One step, one commit, in the plan's order; stop where section 4 says, and at the end for the user's review.
- Every step leaves the tree building and its tests passing; never weaken a test to get there.
- Each step marks its own *Progress* row in its own commit.
- Commit only the step's files, on the feature's branch; push and merge the pull request only on the user's yes; never
  merge locally, amend, rebase, stash or reset.
- Report failures as they are, with the command and its output; don't loop on them, let the user decide.
