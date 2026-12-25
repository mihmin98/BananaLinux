# Follow-ups from the merges of 0.6.0.1, 0.7.0 and main: decisions

What was still open here on 25 December 2026 is in [ideas.md](ideas.md), where new ideas go. This file stays for its
details.

Decided 2026-12-18, from the *Left for later* lists of `.workspace/merges/2026-12-17-26cd684.md`,
`2026-12-18-e66e523.md` and `2026-12-18-5aa0e8d.md`. The next merge report carries these decisions instead of the
items as they stood there.

| # | Item | Decision | Kind |
|---|---|---|---|
| 1 | The fork's own updates through upstream's `update_repo` | Kept open, not now: no releases are published | feature, later |
| 2 | Power scaling per system (and per game) | Open: pros, cons and risks below, waiting for a decision | feature |
| 3 | Game Boy colours with SameBoy | Done: Grey, Green, Pocket and Colour correction; Game Boy Color and Super Game Boy left to the emulator | small |
| 4 | Upstream's RetroAchievements account row beside the fork's tile | Done, option (b): upstream's row hidden while the fork's tile is on | small |
| 5 | PokeDaisy in the image beside the fork's Game Boy companion | Done: the companion stays and is still developed; `kiwami/GB-POKEMON.md` says the saves aren't shared; #17 is already closed | small (docs) |
| 6 | The fork's 32 px pixel icons among upstream's 64 px isometric ones | Nice to have, parked: needs artwork, which no one draws now | parked |
| 7 | The status bar: Tailscale's icon in Glass and Plaza, the Parental controls pill beside it | Nice to have, not scheduled | small / medium |

## 1. Updates from the fork's own releases (`update_repo`)

Upstream's `update_repo = owner/name` (`settings.conf`; `update:215-227`) makes Update's check and download use another
GitHub repository's releases, "a fork that builds and publishes its own packages". The fork's image has over-the-air
updates off instead (`BR2_PACKAGE_KIWAMI_OTA_OFF`, `kiwami/rootfs/usr/libexec/kiwami/ota-off`); update packages copied
to the card still install.

**Decision**: not now, since the fork publishes no releases. Kept as a later improvement. What it would need, when it
comes up:

- Releases holding `banana-<board>-<version>.update.tar` and `SHA256SUMS-<board>.txt`, named as upstream's.
- A version scheme `update`'s `vcmp` orders right: a `-suffix` is a pre-release (`0.8.0-kiwami.1` is older than
  `0.8.0`), and upstream already uses a fourth number (`0.6.0.1`).
- The setting where `update` reads it: `conf_get` reads only `/data/banana/settings.conf`, never the image's default.
- The beta channel kept off: it is upstream's server, and it comes before `update_repo`.
- `ota-off` then goes (or stays for a build without `update_repo`). Upstream's boot guard (0.7.0) puts back the old
  slot when an update never reaches the menu, which makes this safer than when `ota-off` was written.

## 2. Power scaling per system

Power scaling (Settings > Other systems, `kiwami_power_scaling`, off by default) is one switch for every system but the
N64. Since 0.7.0 upstream has a page per system and per game, and `run-retroarch`'s `own <key>` reads a game's value,
then its system's (`<key>.<system>`), then every system's.

**Pros**

- It is turned on where it helps and left off where upstream's profile is tuned: the `performance` systems (SNES, Game
  & Watch, ports) are where it saves the most battery; FinalBurn Neo's four systems and PlayStation run `steady`
  (a 1104 MHz floor for RetroArch's page flips), which the governor replaces, unmeasured.
- One game that misbehaves under it (a heavy SNES chip, a PAL game) gets the system profile back without the switch
  going off for every game (with the game's row too).
- It can be turned on one system at a time, as each is checked on the device. Its manual tests were partial (PS1,
  PAL, fast-forward, BananaFront and N64 never run on the device), so this matches how far it is proven.
- It follows upstream's own model (game, then system, then every system), the way every other row of those pages
  works; the existing row becomes the default for every system.
- No cost while games run: two more lookups in a file when one starts.

**Cons**

- New `kiwami:` hooks in upstream's system page (`addSystemRows`, `settings.cpp:860-881`) and, for games, the game's
  row table (`settings.cpp:7294`). Upstream rearranged Settings in 0.7.0 and again in what became 0.8.0: both places
  are likely to move, and each merge checks them.
- The hook in `run-retroarch` has to move: it is at line 17, `pg()` and `own()` are defined at 21-27. `clocks.sh`
  checks its place (between `setting()` and the Frontend's `case`), so the move and the test change together. The
  other way, `clocks` reading the two files itself, copies upstream's lookup and drifts from it.
- Three levels are harder to follow: "on" for every system, "Same as system" or on/off per system, then per game.
  The game panel's status strip already shows `Auto` or the profile's name, which says what was picked, not why.
- The N64 has to stay out: no row on its page, or a row that can't be turned on.
- More to test: UI tests for the rows, `clocks.sh` for the three levels, and per-system manual checks.

**Risks**

- Upstream may add a per-system clock setting of its own (it already tunes `perf` per system: `steady` for FinalBurn
  Neo in `8507bbd`), which the fork's rows would then duplicate. Medium.
- The per-game value goes in a file named by upstream's pattern (`banana/ra-per-game-<row>.conf`). If upstream later
  clears or renames those files (Reset options, a format change), the fork's goes with them; to look at during the
  investigation (clearing it with Reset options is arguably right). Low.
- A merge that moves the system page past the hook leaves the rows out without an error; the UI test is what finds
  it. Low, with the test.
- The underlying governor is what's least proven, not the rows: a per-system switch doesn't fix a game it handles
  badly, it only lets that game out.

**Ways to do it**, from least to most work:

- (a) No rows: Power scaling leaves out the systems whose `perf` is `steady` (as it leaves out the N64), or a fixed
  list. No hook in Settings; not the user's choice.
- (b) A row on each system's page only. One Settings hook, the `run-retroarch` hook moved.
- (c) Rows on the system's and the game's pages. Two Settings hooks.

*Suggested*: measure FinalBurn Neo and PlayStation with Power scaling on first (the governor's log,
`/data/banana/logs/kiwami-clocks.log`). If they run well, the feature is a nicety; if not, (b) is enough to start.

**Decision**: open.

## 3. Game Boy colours with SameBoy

Upstream's `ra-coreopts` writes the Game Boy palette (grey, green, pocket, gbc, sgb) and colour correction for mGBA,
Gambatte, Gearboy and VBA-M (`ra-coreopts:82-97`); with the fork's SameBoy picked, both rows do nothing.

**Decision**: do it. A `kiwami:` hook calls a fork script that maps the two rows to SameBoy's own options (as
`core-overrides` does for the fork's cores), checked against SameBoy's options at its pin (`aa158a8`); a choice
SameBoy has no match for is said in the row's help or the log.

**Done**: `kiwami/rootfs/usr/libexec/kiwami/coreopts`, sourced by a `sameboy)` arm in `ra-coreopts`. Grey, Green and
Pocket are SameBoy's mono palette (greyscale, lime, olive); Colour correction On and Off its `emulate hardware` and
`off`. Game Boy Color and Super Game Boy stay the emulator's own: SameBoy has them only as other models, whose saved
states don't load in each other (Quick resume), and the row's hints already say "Gambatte and mGBA only". Checked by
`kiwami/tests/coreopts.sh`.

## 4. Upstream's RetroAchievements account row

Since 0.6.0, System has "RetroAchievements account" (`settings.cpp:1035`: name, password, the site's check; no log out).
The fork's RetroAchievements tile signs in and out, remembers accounts, has stats and the games on the card. Both write
`accounts.conf`'s keys.

**Decision**: option (b): upstream's row is hidden while the fork's tile is on (`KIWAMI_RA_GROUP` not `0`), and shown
as upstream's when it's off. Carried beside it: one hash cache for upstream's Achievements page and the fork's tile.

**Done**: `Kiwami::rows` takes the row (`ra_account`) out of System's list when it adds the group, and logs it.
Upstream's own test of the row (`ui/tests/run.sh`, the account typed in through it) reaches it by key, so it runs with
the group left out (`KIWAMI_RA_GROUP=0`, a `kiwami:` line in it; the user's choice). `kiwami/tests/ra-ui.sh` checks
the row isn't there with the group and is with it left out. The first-time setup's account slide is upstream's,
unchanged.

## 5. PokeDaisy beside the Game Boy Pokémon companion

Upstream's image now has PokeDaisy (`run-pokedaisy`, an app tile), its own emulator with a companion on the bottom
panel, for Game Boy, Color, Advance and DS games, with its saves in `/data/apps/pokedaisy`. The fork's companion
(`ui/src/kiwami/gbpk/`) runs on the game panel inside RetroArch, with RetroArch's saves.

**Decision**: the fork's companion stays and is still developed. `kiwami/GB-POKEMON.md` says that a game played in
PokeDaisy and the same game in RetroArch keep separate saves. Draft #17 (second-screen apps, PokeDaisy) is already
closed.

**Done**: `kiwami/GB-POKEMON.md`, *Beside PokeDaisy's own app*: the two ways to play, where each keeps its saves,
and that they aren't shared.

## 6. The fork's pixel icons among upstream's isometric ones

Upstream's system and Settings icons are 64x64 isometric pixel art, drawn in the old 32 px box; the fork's
(RetroAchievements' logo, the trophy, Tailscale, Power scaling) are flat 32x32.

**Decision**: nice to have, parked until there is artwork in upstream's style; no one draws it now.

## 7. The status bar

- Glass and Plaza draw their own status bar (layout themes), so the fork's Tailscale icon, which follows ROCKNIXDS
  Pixel's bar (`ui/src/kiwami/statusbar.h`), isn't there.
- Parental controls' daily-time pill is centred in the bar's free room, measured before the fork moves the bar's left
  part right for the Tailscale icon: with both on, the pill is about the icon's width off and can touch it.

**Decision**: nice to have, not scheduled. The pill is the smaller of the two.

## Not decided in this round

Still carried by the merge reports: SameBoy's speed in BananaFront without threaded video (to measure); `make fuzz`
with the fork's sources; the fork's RetroAchievements pages for C64 and ZX Spectrum games; the fork's Settings text in
upstream's one-sentence-and-hints style; the fork's 7z reader for achievements' hashing beside upstream's `.zip`
hashing; `fix/wifi-saved-rejoin` conflicting with `main`.
