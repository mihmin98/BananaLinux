# 0047 A companion for Castlevania: Aria of Sorrow: investigation

Issue: #47 · Branch: `k/0047-aria-companion` · Status: refined · Confidence: 94% (proceed)

## The request

While Castlevania: Aria of Sorrow plays on one panel, the other shows a companion as detailed as the Pokémon ones,
in place of the generic page set the game has today. Decided with the user:

- **Contents**: a drawn castle map; all 120 souls; the enemy being fought and the bestiary; gear, inventory and
  progress; and, the user's own addition, "what upgrades I can currently get based on my current story progression
  and upgrades".
- **Spoilers**: hidden by default, with a setting that shows everything. While they are hidden, something not found yet
  shows as its area and kind ("An ability soul: Study"), without the name or the exact cell.
- **Reachability rules**: made once on the PC by a fork tool that simulates the movement on the user's ROM, into a small
  file in the image, with hand corrections. The handheld only looks them up.
- **Versions**: the USA release only, told by its SHA-1. Any other ROM with the same header (a hack, a randomizer)
  keeps today's generic page set. Julius mode and Boss Rush get pages of their own.
- **Additions**: a view of the inside of a room, the missing souls in "can get now", and a fix of the tips in today's
  definition.
- **Licence**: MIT, in its own folder. **Test data**: only progress facts from the user's saves.

Out of scope: the European and Japanese versions, the other Castlevania games, changed ROMs.

## Oversights in the requirements

1. **"Can get now" against hidden spoilers.** Listing what can be reached reveals what wasn't found. *Decided*: area
   and kind, and the map marks the area but not the cell. The full name and place show with "Show everything".
2. **Two companions match the same game.** Upstream's Game companion opens Aria's definition first
   (`ui/src/main.cpp`, `gcOn`, just before the `gbGame.open` hook), and the fork's hook does nothing when another
   companion has the game (`Game::open`'s `taken`). Whether the ROM is the exact release is known only after its whole
   8 MB are read, on a thread. *Decided by the changed ROMs answer*: both open, and the new pages take the panel once
   the SHA-1 matches. With another ROM they never appear and the generic pages stay. This needs `taken` to tell the two
   apart, and the panel to become active after `gbaAttach`, which today happens once, at the start.
3. **Luck hardly matters.** The game adds Luck divided by 16 to the odds (*Current state*). From 10 to 66 Luck a first
   Flame Demon soul goes from 1 in 9.3 kills to 1 in 8.7. What helps is the Soul Eater Ring (1 in 3.7). A second copy
   of a soul is half as likely as the first. *Proposed*: show the odds with what is equipped, and name the ring where
   it would help, instead of presenting Luck as the lever.
4. **Julius has nothing to collect.** Placed items aren't created for him (`room_entities.c:237`), and an enemy he
   beats gives no experience, gold, items or souls and isn't counted in the bestiary (`Enemy_DropRewards`). His
   strength grows in fixed steps (`Player_ApplyJuliusStatGrowth`). *Proposed*: his pages are the map, the bosses left
   and the enemy page, without souls, items and "can get now".
5. **Boss Rush marks no map** and rewards nothing per enemy. *Proposed*: one page, with the boss being fought, the time
   and the best time.
6. **The Chaotic Realm isn't on the game's own map.** Its 49 cells are at rows 40 and below, never marked as visited
   (`Map_MarkCurrentCell`) and not part of the completion. *Proposed*: a map of its own while the player is there, with
   the current room only, never the visited state.
7. **Completion above 100%.** The game divides the visited cells by 848, and 883 cells can be marked. *Proposed*: the
   game's own number, as on its map screen.
8. **Hidden walls are spoilers too.** *Proposed*: with spoilers hidden, a breakable wall shows only once broken; "can
   get now" says "behind a hidden wall" only with "Show everything".
9. **Items that aren't always there.** Five exist only in hard mode, and the Chaos Ring only once every soul is owned
   (`room_entities.c:262`, `:280`). *Proposed*: hard-mode items are left out of a normal game's list and counts.
10. **Equipped against owned.** Movement needs the right soul equipped (Undine and Skula are both yellow, so never both
    at once), and the save counts souls owned. *Proposed*: the rules count owned souls and name the one to equip.
11. **A loaded state or another save slot** changes everything at once. *Proposed*: nothing is remembered from one read
    to the next, so the pages follow at the next read.
12. **Sleep, panels, first boot, updates.** The panel code is what the other companions use: it stops with the game on
    sleep and continues after. Both panels and both sizes (640x480, 1024x768) are drawn by one page set. Nothing is
    written to the card but the settings, so updates and first boot have nothing to migrate.

## Suggestions

- **Room view** (*decided: in*). A tap on a map cell shows that room from its collision map: walls, ledges, water and
  the item's exact spot. Already decoded in the prototype. Costs one page state. With spoilers hidden, only visited
  rooms open, and their items not taken yet show as a kind.
- **Souls in "can get now"** (*decided: in*). The missing souls whose enemy is in a reachable room, best odds first,
  with the average number of kills.
- **Fix today's definition** (*decided: in, a commit of its own*). In
  `system/rootfs/usr/share/banana/companions/castlevania-aria-of-sorrow.json`: the true ending needs Succubus, not
  Death; Doppelganger and Rahab have no soul in this game (Dawn of Sorrow's); the "Event souls" and boss lists leave
  names out (Undine, Giant Bat, Minotaur, Man-Eater). It is upstream's file and the whole definition is one line, so any
  change upstream makes to it conflicts in a merge (it has changed once so far, when it was added). The fix is as few
  words as possible, and `lang/es/` translates by the English text, so its lines change too. It is not a `kiwami:` hook (JSON has no
  comments): it goes in `docs/FORK.md`'s list, and is a good candidate to offer upstream.
- **Left out**: writing to the game, enemy positions on the map, a walkthrough. None was asked for.

## Current state

**Today's companion.** `ui/src/gamecomp.{h,cpp}` runs a JSON definition with seven fixed pages of rows, bars, lists and
flags (`docs/COMPANIONS.md`). It has no drawn map and can't combine tables from the ROM with rules. Aria's definition
shows gear and souls as numbers.

**The pattern to follow.** The Game Boy companion (`ui/src/kiwami/gbpk/`): `Game` (what `main.cpp`'s hooks call),
`Reader` (a set of `READ_CORE_MEMORY` reads every 250 ms, the next only once the last was answered), `Host` (the ROM
read and checked on a thread), `Panel`, and `PanelSwitch`, the type of Settings' `gbaPanel` (`ui/src/settings.h:982`).
Upstream's `nds::Pages` it draws with has fixed Pokémon pages (`ui/src/nds/pages.h`), so Aria needs its own page
class on the same `Backend`. `.zip` and `.7z` ROMs are already read (`gbpk/games.cpp:113`).

**The game's data**, from an MIT decompilation of the USA release (LoadsOfBytes, `443f200`; most of it AI-generated).
The tables below were checked against the user's ROM (SHA-1 `abd71fe01ebb201bcc133074db1dd8c5253776c7`, CRC-32
`35536183`) and saves. The odds, the true ending's test and Julius' rules are from its source alone:

| What | Where | Checked |
|---|---|---|
| Rooms, exits, entities | area list pointer at `0x08001990` | 343 rooms, 725 exits, none dangling |
| Placed items | entity kinds 4, 5, 6 | 115, 5 (hard mode), 1 (all souls); 121 different flags |
| Castle map | `0x08116650`, 64x47 cells | 932 cells, 20 save, 8 warp; every cell names a real room |
| Enemies | `0x080E9644`, 0x24 bytes each | 113 (`0x00`-`0x70`), each found in a room; 3 have no soul |
| Souls | enemy table and placed items | 110 dropped + 10 placed = 120 |
| Names, descriptions | pointer list `0x08506B38` | read; also in French and German |
| Room collision | each room's BG layer, some LZ77 | drawn, and walked through (below) |
| Player and progress in RAM | `0x0201325C`, `0x02000060` | the user's save slots: 842 and 417 cells give 99.2% and 49.1%, as their headers say |
| Live enemies in RAM | `0x020004E4`, 0x84 bytes each | **not checked**, from the source alone |

A soul's odds (`src/engine/obj_palette.c:118`): 6 (7 in hard mode, 3 when already owned, 8 more with the Soul Eater
Ring) in `rate * 8 + 32 - Luck / 16`, which is at least 16. The true ending: Flame Demon, Giant Bat and Succubus equipped
when Graham's first form falls (`src/enemy/graham.c:2265`).

**Reachability, prototyped.** A 200-line simulator (in the session's scratchpad, not kept) moves Soma over the ROM's
collision maps with the source's speeds, gravity, water, currents and slopes:

| Check | Result |
|---|---|
| 49% save's abilities | reaches 415 of its 417 visited cells, and all but one of its items |
| 99% save, every ability | reaches 841 of its 842 visited cells |
| Order from a new game | Flying Armor opens the Chapel and Study, where Malphas is; then Skeleton Blaze, Undine, and the rest, as in the game |
| Every ability | 114 of 121 items. Missing: 4 in the Chaotic Realm (its portal is a script), 2 past the Top Floor's last boss room, Yasutsuna (Corridor 25) |

So the rules can be made from the ROM. What it can't show yet is the opposite mistake, a place it calls reachable that
isn't: the saves only prove what was visited. Doors opened by a boss or the story (`doors.c`: the barrier to the last
fight opens when Graham is beaten) were taken as open and need rules of their own.

## What has to change

- `ui/src/kiwami/aria/` (new, MIT): the ROM reader, the memory reader, the rules, the host, the pages (Map with the room
  view, Now, Souls, Enemies, Gear, Progress; Julius' and Boss Rush's).
- `kiwami/tools/` (new): the rules' generator (the simulator, done properly) and its hand corrections. Its output, a
  data file in the image, holds room numbers and ability sets, and nothing of the game's text or graphics.
- **Hooks.** No new ones in `ui/src/main.cpp`: its `gbGame` lines call a small dispatcher over both companions. The type
  in `settings.h` stays one line. `PanelSwitch` learns the third panel, and the dispatcher and the switch move out of
  the GPL folder so that `aria/` includes nothing from it.
- **Settings** (`ui/src/kiwami/kiwami.cpp`, Second screen): "Castlevania: Aria of Sorrow" (Off, On) and its spoilers row
  (Hidden, Show everything). Off by default, which leaves upstream's behaviour as it is.
- `ui/src/kiwami/kiwami.mk` (the new folder), `docs/FORK.md`, `kiwami/tests/`, and the definition's fix. No new
  dependency.

## Options

1. **Own code and pages, rules from a tool** (*recommended, decided*). The only one that gives a drawn map, names,
   odds and "can get now".
2. **Extend upstream's definition format** with a map and ROM names. Every game could use it, but it is a large change in
   upstream's engine, a conflict at every merge, and still has no place for the rules.
3. **A better definition only.** Names as lists, all souls as flags. Small, but no map, no odds and no "can get now".

For the rules, simulating on the handheld was left out (up to about 20 s per set of abilities on this PC, beside a
running game), and so was writing them by hand (121 items and 13 walls, with two saves as the only check).

## Risks

- **A wrong "you can get this".** The worst failure for the user. Kept low by the hand corrections, a check of every
  item's rule against the prototype's order, and playing from the 49% save. A wrong rule is one line in a data file.
- **Live enemies.** Reading every enemy slot is about 6 KB, 18 KB as text on RetroArch's pipe; with the rest, 22 KB four
  times a second. *Proposed*: the enemy slots are read only while the Enemies page shows, or a boss fight is on (a
  state bit); otherwise a set is about 4 KB of text.
- **Performance and footprint.** Pages are drawn again only when something changed. The ROM's tables are read once, on a
  thread. Nothing runs when the row is off, or for another game.
- **Upstream.** `main.cpp` and `settings.h` change often (268 and 194 commits since October), which is why no hook is
  added. A companion of upstream's own for this game would retire this one.
- **Boards.** Only an RG DS Plus is available to test on; 640x480 is checked headless only.
- **Security.** Nothing listens and nothing is sent. The ROM is confirmed by its SHA-1 before its tables are followed.

## Checklist

| Area | Finding |
|---|---|
| Upstream and the fork's rules | Own folder, existing hooks reused; the definition's fix is the one change of an upstream file |
| Existing behaviour | The Game Boy companion shares the hooks: its tests must pass unchanged. `gbpk-ui.sh`, `panel-status-ui.sh` and `power-scaling-ui.sh` check the settings rows' log line, which gets new keys |
| Both boards, both panels | One page set at both sizes (oversight 12) |
| Sleep and the lid | As the other companions; a read unanswered for 10 s is asked again |
| Boot, first boot, updates | n/a: nothing at boot, nothing to migrate |
| The card and the network | The rules are in the image. No network. A missing or broken ROM leaves the generic pages |
| Games and emulators | Work RAM only, which gpSP, mGBA and BananaGBA all give; BananaFront through its memory export. No launcher changes |
| Performance and footprint | *Risks* |
| Dependencies | None added |
| Errors and edge cases | Title screen and menus (the game mode at `0x02000010`), a state loaded, an empty save, a name that doesn't fit |
| Security | *Risks* |
| Testing | Below |

## Testing

- **Headless, in CI** (no ROM): the memory reader, odds, rules and spoiler rules on made-up memory; "can get now" on the
  two saves' progress facts (visited cells, abilities, flags, items: no name, no play time); the pages at both sizes with
  a stand-in for the ROM's tables; the rows; a ROM with the same header and another SHA-1 keeping the generic pages.
- **With the ROM, on this PC**: every table above, and the rules file made again and compared.
- **On the device**: live enemies, a boss fight, a sleep, a state loaded, Julius mode, Boss Rush, and "can get now"
  against real play from the 49% save. The companion logs what it opened, and each change of room with the number of
  items it calls reachable, in banana-ui's log.

## Open questions

1. What does an unfound item show while spoilers are hidden? Its area and kind.
2. Where do the rules come from? A tool on the PC, a small file in the image.
3. What about changed ROMs? The generic companion keeps them.
4. Which additions? Room view, souls in "can get now", the definition's fix.
5. Which licence? MIT, in its own folder.
6. What of the saves may be committed? Progress facts only.
7. The answers marked *Proposed* (oversights 3 to 11, and the live enemies)? Taken as proposed: the user accepted the
   report with them.
8. What lies behind a boss not beaten yet? Not in "can get now"; the boss, when its door can be reached, has a line of
   its own there. (Asked while planning, as are the next two.)
9. Does a boss fight switch the page? Yes, to Enemies, and back afterwards unless another page was picked.
10. Which device tests? A normal game part way, on the RG DS Plus, but not now: the user can't play on the device, and
    the tests move to an issue of their own if they say so.
