# 0047 A companion for Castlevania: Aria of Sorrow: plan

Issue: #47 · Branch: `k/0047-aria-companion` · Investigation: [investigation.md](investigation.md) · Status: done

## Summary

While the USA release of Castlevania: Aria of Sorrow plays, the other panel shows six pages: **Map** (the castle,
whole or near, and the inside of a room), **Now** (what can be got with the abilities and progress so far), **Souls**,
**Enemies** (the bestiary and the boss being fought), **Gear** and **Progress**. Julius mode has three pages of its
own, Boss Rush one. Off by default, spoilers hidden by default.

The approach is the investigation's option 1: own code in `ui/src/kiwami/aria/` (MIT) that reads the player's ROM for
names and tables and the game's memory for the state, and a rules file made on the PC by simulating Soma's movement on
the ROM's rooms. `main.cpp` gets no new hook: a dispatcher takes the place of the Game Boy companion in the ones it
has.

### Refinements over the investigation

- **The handheld follows the rules, it doesn't only look them up.** The file holds, for each room, which exits and items
  can be reached from which entrance with which abilities, and what opens each gate. The handheld walks that small graph
  (343 rooms, 725 exits) when the abilities, flags or visited cells change. Storing the answer for every combination
  instead would take a table for each set of abilities, bosses and flags. No movement is simulated on the handheld.
- **At most one Guardian and one Enchanted soul in one crossing.** The game lets only one of each be equipped, so the
  simulator doesn't combine Undine with Skula, or two of Flying Armor, Giant Bat and Black Panther, within a room.
  Swapping them in the pause menu in mid-air is left out: a room that needs it gets a line in the corrections.
- **Today's definition has two more wrong statements**, also from Dawn of Sorrow: Balore "breaks ice blocks" (here it is
  a punch), and 24 ability souls (there are 6). They are fixed in the same step.
- **The 49% save is a hard mode game.** Its lists count the five hard-mode items, and the odds use hard mode's.
- **`readRomFile()` can't be shared**: it is in the GPL folder. `aria/` has a reader of its own (some forty lines) on
  upstream's `readZip()` and the fork's `ra::read7z()`.

## Acceptance criteria

- **A1**: given a fresh card, when Settings > Other systems > Second screen is opened, then *Castlevania: Aria of
  Sorrow* (Off, On) is Off and *Aria of Sorrow: spoilers* (Hidden, Show everything) is Hidden; choosing a value writes
  it to `settings.conf`.
- **A2**: given the row is Off, or the game is another one, then nothing of the companion is opened or read, and
  upstream's companions behave as on `main`.
- **A3**: given the row is On and the ROM's SHA-1 is the USA release's (plain, `.zip` or `.7z`), when the game starts,
  then the new pages take the panel once the ROM is checked, whether *Game companion* is on or off. Until then the panel
  shows what it does today.
- **A4**: given a ROM with the same header and another SHA-1, or one that can't be read, then the generic pages stay
  (or the tiles, with *Game companion* off), nothing is asked of the game by the new companion, and the log says why.
- **A5**: given the pages show, then the corner and the Companion button switch to the menu and back, F shows the
  menu, as with the other companions. With no save loaded (title screen, file menus) the page says it is waiting for
  one.
- **A6**: given a game in the castle, then Map shows the visited cells, save and warp rooms and the player's room as
  the game's memory has them, with the game's own completion. *Zoom in* shows it twice as large, dragged with a
  finger, centred on the room picked or else on the player; *Zoom out* goes back. The zoom is kept until the game
  closes.
- **A7**: given the Chaotic Realm, then Map shows it apart, with the current room only.
- **A8**: given a visited room, when it is opened from the map, then its walls, ledges, water and items not yet taken
  are drawn from the ROM. With spoilers hidden a room not visited doesn't open.
- **A9**: given a game state, then Now lists the items that can be reached with the souls owned and the story so far,
  ability souls first, then movement souls, gear and the rest, each with the soul to equip where one is needed; and
  the missing souls of enemies in reachable rooms, best odds first. Things behind a boss not beaten aren't listed or
  counted.
- **A10**: given a boss not beaten whose door can be reached, then Now has a line for it above the lists.
- **A11**: given spoilers are hidden, then an item not taken shows as kind and area, a boss or enemy not met and its
  soul as `???` (a boss with its area), a breakable wall only once broken, and the ending's souls not at all. With
  *Show everything* all of them show.
- **A12**: given the Souls page, then all 120 are listed by colour with how many are owned, and the one picked shows its
  effect, its enemy, where it is, and the odds: with what is equipped, with the Soul Eater Ring, and for another copy.
- **A13**: given a boss fight starts, then the panel shows Enemies with that boss's HP, weaknesses, resistances and
  drops, and returns to the earlier page at its end, unless another page was picked meanwhile. Enemy slots are read
  only during a boss fight or while Enemies shows.
- **A14**: given Gear and Progress, then stats, equipment and inventory, and the counts of cells, items, souls,
  enemies, warp rooms and bosses are the save's. Hard-mode items count only in a hard game, the Chaos Ring only once
  all souls are owned.
- **A15**: given Julius mode, then only Map, Enemies and Bosses show; given Boss Rush, one page with the boss, the
  time and the best time.
- **A16**: given a state is loaded, another slot is started, or the handheld slept, then the pages follow the next set
  of reads and nothing of the state before stays.
- **A17**: given 640x480 and 1024x768, Dark and Light, then the pages fit, with the longest names, empty and full lists.
- **A18**: given the pages show and nothing in the game changed, then nothing is drawn again; following the rules
  takes under 1 ms on this PC, and the rules file is under 64 KB.
- **A19**: given today's generic definition, then its tips, souls and boss list are right for this game, in English
  and Spanish.
- **A20**: given a clone without the ROM, then `ci.sh` checks that the rules file is the one its tool, corrections and
  ROM hash made.

## Risks

- **A wrong "you can get this"** is the worst failure. Guards: the generator's checks against both saves and the
  ability order (step 5), the golden lists (step 6), corrections as one line each. The saves can't prove that a place
  called reachable isn't; only play can, and no device test is run for now (*Manual tests*).
- **Seeding from visited cells** can credit an entrance that was never used, when a room's two sides share one cell.
  Kept small by seeding only the entrances in that cell; a wrong one is a correction.
- **The generator's time** isn't known: the prototype took up to about 20 s for one set of abilities over the whole
  castle. Working room by room, and skipping a set when a smaller one already reaches everything, should bring it to
  minutes. It runs by hand on the PC, never in the build or in CI.
- **Live enemies** come from the decompilation alone and were never seen working. If their layout is wrong, the fight
  page shows a boss without HP: a slot counts only when its update function is the one the ROM gives that enemy.
- **The Game Boy companion** shares the hooks that move (step 2): `gbpk-ui.sh` and `gbpk-units` must pass unchanged.
- **Performance and footprint**: a set is about 4 KB of text every 250 ms, and 11 KB more every 500 ms with the enemy
  slots (46 reads, under `BCOMP_MAX_REQ`'s 64). ROM tables are read once on a thread, pages drawn on a change only.
  The image grows by the rules file and the code.
- **Conflicts with upstream**: no new hook. Lines that are already the fork's change in `main.cpp` (3) and
  `settings.h` (2). The definition is one line of upstream's, so any change of theirs to it conflicts: take theirs,
  and the check of step 1 says what is still wrong.
- **Never seen on a handheld**: the user can't play on the device now. Speed, touch and the whole of Julius mode and
  Boss Rush rest on headless tests until then.

## Mockups

[round1.html](mockups/round1.html) has two layouts each for Map and Now, [round2.html](mockups/round2.html) the picks.
Picked by the user on 25 December 2026:

- **Map**: A and B combined. It opens whole, with the side panel (room picked, *Look inside*, areas with something to
  get); *Zoom in* is B's near view over the full width, where a tap on a room looks inside at once.
- **Now**: A, what matters first. **First page**: Map.
- **The other pages**: as drawn in round 1.

## Steps

Each step is one commit, and leaves the tree building and `make test` passing. A tab appears in the step that adds its
page. Each step marks its own row in *Progress*.

### 1. Today's definition: right for this game

- **Files**: `system/rootfs/usr/share/banana/companions/castlevania-aria-of-sorrow.json`,
  `system/rootfs/usr/share/banana/companions/lang/es/castlevania-aria-of-sorrow.json` (changed; upstream's, no
  `kiwami:` line as JSON has no comments), `kiwami/tests/aria-definition.py` (new), `kiwami/tests/ci.sh`,
  `docs/FORK.md` (changed).
- **Change**: as few words as possible, the files staying on one line:
  - Tips: `Giant Bat and Death souls` becomes `Giant Bat and Succubus souls`; `the slide-breaking Balore soul` becomes
    `the Balore soul`.
  - Souls: `Balore (break ice blocks), `, `Doppelganger (gear sets), ` and `Rahab (swim), ` go. *Event souls* gets
    `Undine` at bit 6 and `Giant Bat` at bit 8. *Ability soul flags* `total` 24 becomes 6.
  - Bosses: as upstream has them, 11 (*Deviations*, 25 December).
  - `lang/es`: the English keys follow, and their Spanish texts the same way.
  - `docs/FORK.md`: both files in the list of upstream's files changed without a hook, and what to do at a conflict.
- **Tests**: `aria-definition.py` first, failing on today's files ("names Doppelganger, which has no soul in this
  game"): no soul of Dawn's is named, the ending's three are right, ten event souls and eleven bosses at their bits,
  the mask agrees with the list, every changed English text has its Spanish one. Then `python3
  tools/companions/validate.py -q`, `make test`.
- **Commit**: `Aria of Sorrow companion: today's definition no longer describes Dawn of Sorrow's souls`

### 2. One dispatcher for the fork's companions

- **Files**: `ui/src/kiwami/companions.h`, `ui/src/kiwami/companions.cpp` (new, MIT),
  `ui/src/kiwami/gbpk/panel.{h,cpp}`, `ui/src/kiwami/gbpk/game.cpp` (changed), `ui/src/main.cpp`, `ui/src/settings.h`
  (hook, existing lines), `docs/FORK.md` (changed).
- **Change**: no behaviour changes.
  - `kiwami::PanelSwitch` moves from `gbpk/panel.h` to `companions.h` as it is, `pending(gbpk::Host*)` included.
  - `kiwami::Companions` has `gbpk::Game`'s public functions (`open`, `attach`, `active`, `requests`, `feed`, `release`,
    `close`, `script`) with the same signatures, and hands each to its one member.
  - `main.cpp`: the include (line 48), the type of `gbGame` (3042) and the script line (2154). The other seven
    `gbGame` lines stay. `settings.h`: the include (25) and the type of `gbaPanel` (982).
  - `docs/FORK.md`, *What the fork shadows*: `PanelSwitch`'s new place and the dispatcher.
- **Tests**: `kiwami/tests/gbpk-ui.sh` and `gbpk-units` unchanged and passing, `ui-objects.sh`, `make test`, `make -C
  ui`.
- **Commit**: `Aria of Sorrow companion: the game hooks call a dispatcher outside the Game Boy companion's folder`

### 3. The ROM's tables

- **Files**: `ui/src/kiwami/aria/rom.{h,cpp}`, `ui/src/kiwami/aria/romfile.{h,cpp}`, `ui/src/kiwami/aria/NOTICE` (new),
  `ui/src/kiwami/kiwami.mk` (changed), `kiwami/tests/aria-units.cpp`, `kiwami/tests/aria/madeup.h` (new),
  `kiwami/tests/ci.sh`, `docs/FORK.md` (changed).
- **Change**:
  - `std::vector<uint8_t> readRom(const std::string& path)`: plain, `.zip`, `.7z`; empty when unreadable or over 32 MB.
  - `bool isUsa(rom)`: `nds::sha1Hex` against `abd71fe01ebb201bcc133074db1dd8c5253776c7`.
  - `std::shared_ptr<const Rom> Rom::load(bytes, std::string* why)`: rooms (area, number, place, size, exits,
    entities), map cells with walls, doors and breakable edges, placed items with flag and kind (normal, hard, all
    souls), enemies, the 120 souls, item tables, names and descriptions, at the addresses in the investigation. Every
    read is bounds-checked: a bad pointer gives `why` and null.
  - `Collision Rom::collision(room)`: made when asked for (LZ77 or plain), not at load, so the memory used stays small.
  - `NOTICE`: the MIT decompilation the addresses and constants come from, with its copyright lines and licence.
  - `kiwami.mk`: `SRC += $(wildcard src/kiwami/aria/*.cpp)` and the header line, as `gbpk/` has.
- **Tests**: `aria-units` (built with `-Wall -Werror`, and once with `-fsanitize=address,undefined`) on a made-up ROM
  that `madeup.h` builds (four rooms, invented names, one LZ77 room): each table; truncated and with each pointer
  broken, no crash and a reason. With `ARIA_ROM=<path>` it also checks the real one: 343 rooms, 725 exits, 932 cells,
  20 save and 8 warp rooms, 121 items (115, 5, 1), 113 enemies, 120 souls. Without it, it says that part was skipped.
  `ui-objects.sh`.
- **Commit**: `Aria of Sorrow companion: the ROM's rooms, items, enemies and souls`

### 4. The game's memory, the odds and what is a spoiler

- **Files**: `ui/src/kiwami/aria/reader.{h,cpp}`, `state.{h,cpp}`, `spoilers.h` (new), `kiwami/tests/aria-units.cpp`,
  `kiwami/tests/ci.sh` (changed), `kiwami/tests/aria/save-facts.py`, `kiwami/tests/aria/progress-49.txt`,
  `progress-99.txt` (new).
- **Change**:
  - `Reader`: the base set every 250 ms (mode, area and room, visited cells, flags, warps, bosses, player, current
    stats, position: about 1.2 KB), the next only once answered, asked again after 10 s; `want(bool enemies)` adds the
    46 slots every 500 ms. Replies through `pkmn::parseReply`; an address it didn't ask for is ignored, as the generic
    companion's last ones are at the takeover.
  - `State parse(const Memory&, const Rom&)`: a plain value made anew from each set. Mode is one of waiting, castle,
    realm, Julius, Boss Rush. An enemy slot counts only when its update function is that enemy's in the ROM.
  - `Odds soulOdds(enemy, luck, owned, ring, hard)`: 6 (7 hard, 3 owned, 8 more with the ring) in `max(16, rate * 8 +
    32 - luck / 16)`.
  - `spoilers.h`: `itemLabel`, `enemyLabel`, `soulLabel`, `bossLabel`, `wallShown`, each taking *Hidden* or *Show
    everything*.
  - `save-facts.py`: writes a save slot's visited cells, picked items, souls, flags, bosses and difficulty; no name,
    no play time.
- **Tests**: `aria-units`: pacing and the 10 s; a set in pieces and foreign replies; every field; the two saves give
  417 and 842 cells, 49.1% and 99.2%; a state of another slot leaves nothing; odds (Merman 6 in 87, 14 with the ring);
  each label both ways.
- **Commit**: `Aria of Sorrow companion: the game's state read from its memory`

### 5. The rules: a tool that walks the castle

- **Files**: `kiwami/tools/aria-rules.cpp`, `kiwami/tools/aria-rules.sh`, `kiwami/tools/aria-fixes.txt`,
  `kiwami/rootfs/usr/share/banana/companions/aria/rules.txt` (new), `kiwami/tests/ci.sh`, `docs/FORK.md` (changed).
- **Change**:
  - `aria-rules.cpp` links `aria/rom.cpp`. For each room and entrance it moves Soma over the collision map with the
    source's speeds, gravity, water, currents and slopes, for each set of slide, double jump, kick and high jump with
    at most one Guardian (Flying Armor, Giant Bat, Black Panther) and one Enchanted soul (Undine, Skula): 192 sets,
    skipping one when a subset of it already reaches everything. It keeps the smallest sets that reach each exit and
    item.
  - Gates come from the ROM's entities: boss doors with their boss bit, breakable walls 0 to 12, the floor switch, the
    wrecking balls and input challenge, the barrier (Julius, Graham), the portal (flag 0x7B), and time-stopped places
    (Galamoth).
  - `aria-fixes.txt`: one correction a line (`allow`, `deny` or `need`, room, entrance, exit or item, abilities) with
    its reason. The known ones: the realm's 4 items, the 2 past the Top Floor's last boss room, Yasutsuna in Corridor
    25.
  - `rules.txt`: a header (format 1, SHA-1 of the ROM, the tool, `rom.cpp` and the corrections), then rooms, edges and
    gates as numbers. Nothing of the game's text or graphics.
  - `aria-rules.sh <rom>` builds the tool and writes the file; `--check` compares the header's hashes with the sources
    (no ROM needed); `--check <rom>` makes it again and compares; `--verify <rom>` prints the checks below.
- **Tests**: `--verify`: at least 415 of the 49% save's 417 cells and 841 of the other's 842; the ability order from a
  new game as in the investigation; all 121 items reached with everything, or named in the corrections. In `ci.sh`:
  `--check`, that each correction names a room and target the file has, and the size under 64 KB.
- **Commit**: `Aria of Sorrow companion: the rules of what can be reached, made from the ROM`

### 6. What can be got now

- **Files**: `ui/src/kiwami/aria/rules.{h,cpp}` (new), `kiwami/tests/aria-units.cpp` (changed),
  `kiwami/tests/aria/now-49.txt`, `now-99.txt`, `now-new.txt` (new).
- **Change**:
  - `Rules::load(path, why)`: refuses another format or ROM hash (the pages then work without Now's lists, and the log
    says so).
  - `Reach Rules::reach(const State&)`: a walk from the start room and the entrances in visited cells, through edges
    whose smallest set is owned and gates that are open. A boss not beaten closes what is behind it, and its door
    reached makes it a *boss within reach*.
  - `Now now(const Reach&, const State&, const Rom&)`: items not taken, in A9's order, each with what to equip;
    missing souls whose enemy is in a reached room, best odds first; bosses within reach; counts by area. Made again
    only when the souls, flags, items, bosses, visited cells, luck or accessory changed.
- **Tests**: `aria-units`: a small made-up graph for each rule (one-way, gate, boss, two souls, equip); the committed
  lists for the two saves and a new game (item flags and numbers, looked through by hand once against the ROM's maps
  before they are committed); more abilities never reach less; the walk timed under 1 ms.
- **Commit**: `Aria of Sorrow companion: what can be got with the souls and progress so far`

### 7. The companion on the panel: rows, takeover, Gear

- **Files**: `ui/src/kiwami/aria/{game,host,panel,draw,pages}.{h,cpp}`, `kiwami/tests/aria-ui.sh` (new),
  `ui/src/kiwami/companions.{h,cpp}`, `ui/src/kiwami/kiwami.cpp`,
  `kiwami/tests/{gbpk-ui,panel-status-ui,power-scaling-ui,ci}.sh`, `docs/FORK.md` (changed).
- **Change**:
  - Rows after *Pokémon: Game Boy Color*: `kiwami_aria_companion` (`off`, `on`) and `kiwami_aria_spoilers` (`hidden`,
    `all`), read at each game's start. The three scripts that assert Second screen's log line get the two keys.
  - `aria::Game::open`: for `gba`, the row on and the header's title and code. The dispatcher doesn't pass it `taken`,
    so it opens beside the generic companion. It makes the reply pipe when there is none.
  - `aria::Host`: reads and checks the ROM on a thread. `active()`, `requests()` and `feed()` claim nothing until the
    SHA-1 matched.
  - `PanelSwitch` learns the third panel: opened at `gbaAttach` with the look, active from the first `update()` after
    the match.
  - `draw`: the companions' look on `Backend` (boxes, cached text, bars, scrolling lists, touch areas; Dark, Light and
    Glass), following `nds/pages.cpp`. `pages`: a table of pages, the tabs drawn from it, the waiting page, and Gear.
  - Log: `aria companion: <title>`, `confirmed`, `not the USA release: <sha1>`, and at each change of room `room
    <area>/<n>: <items> items, <souls> souls, <bosses> bosses within reach`, for the device tests.
  - Headless verbs: `ariapanel <screen> <progress file> [rom]` (the made-up ROM's tables without a ROM), `ariafeed
    <progress file>`.
- **Tests**: `aria-ui.sh` at both sizes: the rows, off by default, and what A writes; the takeover with the generic
  companion on and off; a ROM with the same header and another SHA-1 keeping the generic pages with nothing asked;
  corner, Back and F; the waiting page; Gear's values, longest names; Dark, Light and Glass; a second feed of the same
  state draws nothing. The other companions' scripts.
- **Commit**: `Aria of Sorrow companion: its pages on the game panel, with Gear`

### 8. The map

- **Files**: `ui/src/kiwami/aria/page_map.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`, `kiwami/tests/aria-ui.sh`
  (changed).
- **Change**: Map becomes the first page, as in round 2: 8 px cells whole, 16 px near (at 640x480), one texture made
  again only when a cell, the room or the selection changes. A tap picks the nearest room within a cell and a half.
  The side panel lists the areas with something to get: a tap lights the area, a second one opens Now (once step 10
  adds it). Dragging stops at the castle's edges. In the Chaotic Realm the current room alone. With *Show everything*,
  rooms not visited and marks for items.
- **Tests**: `aria-ui.sh`: opens on Map; pixels of a visited, unvisited, save, warp and current cell; pick, zoom,
  drag, zoom kept after another tab; the realm; the 49% and 99% states; a broken wall shown, a whole one not.
- **Commit**: `Aria of Sorrow companion: the castle map, whole and near`

### 9. Inside a room

- **Files**: `ui/src/kiwami/aria/page_room.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`, `kiwami/tests/aria-ui.sh`
  (changed).
- **Change**: *Look inside*, and a tap in the near view, show the room from `Rom::collision`, fitted to the box:
  walls, ledges, water, slopes, the player when there, items not taken as kind or name with what they need, the exits'
  areas. *Map* goes back to the view it was opened from. Not opened for a room not visited while spoilers are hidden:
  the side panel says so.
- **Tests**: `aria-ui.sh`: the made-up plain and LZ77 rooms, the widest and tallest shape (16 cells), refused when not
  visited, opened with *Show everything*, an item gone once its flag is set.
- **Commit**: `Aria of Sorrow companion: a look inside a room`

### 10. Now

- **Files**: `ui/src/kiwami/aria/page_now.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`, `kiwami/tests/aria-ui.sh`
  (changed).
- **Change**: mockup A: the bosses within reach on top, items left, souls right, each scrolling by itself. A tap on an
  item shows its area on the map (its room with *Show everything*), on a soul the enemy once step 12 is in. Opened
  from the map's area list it shows that area alone, with a way back to all. Empty lists say so in words.
- **Tests**: `aria-ui.sh`: the 49% state's rows in order, hidden and shown; "equip"; a boss line and its going once
  beaten; empty and full lists; an area alone; no name of an item not taken anywhere in the hidden run's text trace.
- **Commit**: `Aria of Sorrow companion: what you can get now`

### 11. Souls

- **Files**: `ui/src/kiwami/aria/page_souls.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`, `kiwami/tests/aria-ui.sh`
  (changed).
- **Change**: four colours with their counts, the list, and the soul picked: effect and MP from the ROM, enemy, areas,
  the three odds as in the mockup. A soul that lies in the castle says so instead of odds. *Show on the map* and *The
  enemy*.
- **Tests**: `aria-ui.sh`: counts of both saves, owned, missing and `???`, odds with and without the ring equipped, a
  placed soul.
- **Commit**: `Aria of Sorrow companion: the 120 souls`

### 12. Enemies and the boss being fought

- **Files**: `ui/src/kiwami/aria/page_enemies.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`,
  `ui/src/kiwami/aria/panel.cpp`, `kiwami/tests/aria-units.cpp`, `kiwami/tests/aria-ui.sh` (changed).
- **Change**: the bestiary and the enemy picked, as in the mockup. The boss fight bit switches to Enemies and back
  (A13), as the Game Boy panel's `inBattle` does. During a fight the boss's HP; outside one, the enemy last hit while
  the page shows. `Reader::want` follows the page and the fight.
- **Tests**: units: a boss of several slots gives one entry, a slot with another update function none. `aria-ui.sh`:
  fight on and off, a page picked meanwhile kept, slots asked only when A13 says (the requests counted), HP full, low
  and 0.
- **Commit**: `Aria of Sorrow companion: the bestiary and the boss being fought`

### 13. Progress

- **Files**: `ui/src/kiwami/aria/page_progress.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`,
  `kiwami/tests/aria-ui.sh` (changed).
- **Change**: the five bars, the eleven bosses (beaten, within reach, `???`), the ending's box: the books found
  while hidden, the three souls and what to do with *Show everything*.
- **Tests**: `aria-ui.sh`: both saves' numbers, hard against normal item totals, completion above 100%, both spoiler
  settings.
- **Commit**: `Aria of Sorrow companion: progress and bosses`

### 14. Julius mode and Boss Rush

- **Files**: `ui/src/kiwami/aria/page_modes.cpp` (new), `ui/src/kiwami/aria/pages.{h,cpp}`,
  `kiwami/tests/aria-units.cpp`, `kiwami/tests/aria-ui.sh` (changed).
- **Change**: Julius' set (Map with his HP and MP in the side panel, Enemies without drops, Bosses) and Boss Rush's
  page (boss, HP, weaknesses, time, best time). The set follows the mode at the next read, on its first page.
- **Tests**: `aria-ui.sh`: castle to Julius to Boss Rush to waiting in one run, the tabs of each, no soul or item in
  Julius' text trace, no best time yet.
- **Commit**: `Aria of Sorrow companion: pages for Julius mode and Boss Rush`

### 15. Final check

- `make test`, `make -C ui`, `make -C system/bananad CFLAGS="-O2 -Werror"`, `kiwami/tests/ci.sh .buildroot`.
- The fork's tests in `kiwami/tests/`; `aria-units` with `ARIA_ROM`, and `aria-rules.sh --check <rom>` and `--verify
  <rom>`.
- The hooks: `git diff --stat main...HEAD` and `git grep -n 'kiwami:'` agree; one new hook (*Deviations*), five existing lines changed.
- With the fork's options off, `make test`'s renders in `ui/tests/out/` match `main`'s, but for the generic
  definition's fixed words.
- The page's draw time (`bench 120` on Map and Now) and the image's growth, written in *Notes from the runs*.
- `kiwami/DEPENDENCIES.md`: nothing to add. `docs/FORK.md` as steps 1, 2, 3, 5 and 7 left it; `CLAUDE.md`, *Layout*: a
  paragraph on `aria/` and its tool.
- Nothing of the game's text or graphics, no ROM, no save, no player's name in the branch.
- The manual tests each have an honest outcome; what isn't `passed` is on the list *What still needs real use on the
  handheld*, in an issue of its own if the user says so, else in `.workspace/ideas.md`.
- `kiwami/CHANGELOG.md`: the companion, its two rows and defaults, the definition's fix.
- Work found along the way: listed for the user, and an issue or an idea kept for each, as they chose.
- Every acceptance criterion is met: its tests passed, or it is on that list. This plan's Status is `done`.

## Automated tests

| Test | Where | What it checks | Criteria |
|---|---|---|---|
| Definition | `kiwami/tests/aria-definition.py` (`ci.sh`) | Souls, bosses, ending, masks, Spanish lines | A19 |
| Dispatcher | `kiwami/tests/gbpk-ui.sh`, `gbpk-units` (`ci.sh`) | The Game Boy companion unchanged after the move | A2 |
| ROM units | `kiwami/tests/aria-units.cpp` (`ci.sh`) | Tables on a made-up ROM, plain, zip and 7z; damaged ones; the real one with `ARIA_ROM` | A3, A4 |
| State units | `aria-units.cpp` | Pacing, fields, both saves, slot change, odds, labels | A6, A11, A12, A14, A16 |
| Rules file | `kiwami/tools/aria-rules.sh --check` (`ci.sh`) | Made by the committed tool, corrections and ROM hash; size | A18, A20 |
| Rules against the saves | `aria-rules.sh --verify <rom>` (this PC) | Cells reached, ability order, every item | A9 |
| Now units | `aria-units.cpp` | Golden lists, gates, bosses, equip, time | A9, A10, A18 |
| Rows, takeover, switching | `kiwami/tests/aria-ui.sh` (`ci.sh`) | Defaults and writes; the SHA-1; generic on and off; corner, Back, F; waiting | A1-A5 |
| Map, room | `aria-ui.sh` | Cells, zoom, drag, realm, rooms | A6, A7, A8 |
| Now, Souls, Progress, Gear | `aria-ui.sh` | Rows, order, odds, counts, both spoiler settings | A9-A12, A14 |
| Fight | `aria-ui.sh`, `aria-units.cpp` | Switch and return, HP, slots asked only when needed | A13 |
| Modes | `aria-ui.sh` | Julius, Boss Rush, waiting, one after another | A15, A16 |
| Looks | `aria-ui.sh` | Both sizes, Dark, Light, Glass, longest names, empty and full; nothing drawn again without a change | A17, A18 |

## Manual tests

The user can't play on the device now, so these start as `not run` and don't hold up the merge; if the user says so,
they become an issue of their own at the final check. The user can test a normal game part way; a new game, Julius
mode and Boss Rush aren't planned on the device and are named on the *real use* list as checked headless only.

On an RG DS Plus, with an image from the branch, the row On and spoilers Hidden unless said. Logs are fetched over SSH
(Settings > Network > SSH, `scp -O`) or from the card on a computer: `banana/logs/banana-ui.log` on the card is
`/data/banana/logs/banana-ui.log` on the device (copy it before restarting the menu).

| # | Board | Steps | Expected | Logs to collect | Criteria | Outcome |
|---|---|---|---|---|---|---|
| M1 | rgds-plus | Start the game in RetroArch with *Game companion* on, then again with it off; load the save | The new pages within a few seconds; waiting until the save is loaded; map and counts as the game's own screens | `banana-ui.log` (`aria companion:` lines), photo of Map and of the game's map | A3, A5, A6, A14 | quick check |
| M2 | rgds-plus | Pick rooms with a finger, zoom, drag, look inside five visited rooms | The room meant is picked; dragging follows; the walls are the game's | photos | A6, A8 | skipped |
| M3 | rgds-plus | Go for three items and two souls Now lists; note anything it lists that can't be reached | Each can be got as it says, and leaves the list within a second | `banana-ui.log` (`room` lines), notes of area and kind | A9 | quick check |
| M4 | rgds-plus | Start a boss fight Now names, win it | The Now line; Enemies by itself, HP falling with each hit; back after; new things on Now | `banana-ui.log`, photo in the fight | A10, A13 | skipped |
| M5 | rgds-plus | Save a state, take an item, load the state; then load another slot | The pages follow within a second each time | `banana-ui.log` | A16 | skipped |
| M6 | rgds-plus | Close the lid for 3 minutes in the castle, open it, play on | The pages go on by themselves | `banana-ui.log`, `/data/banana/logs/sleep.log` | A16 | skipped |
| M7 | rgds-plus | Play 10 minutes with Enemies showing, the game's fps counter on; the same with the row off | The same speed, no stutter | `banana-ui.log`, the fps seen each time | A13, A18 | skipped |
| M8 | rgds-plus | M1 and M4 in BananaFront | As in RetroArch | `banana-ui.log` (the "memory export" line) | A3, A13 | skipped |

Notes from the runs (what the logs showed, what was fixed):

- **25 December 2026, image 0.7.0 built from `3ec6e016`, RG DS Plus, a session of 155 s in RetroArch with mGBA.** The
  user did M1 and M3 and says both looked fine; the others were left out by choice.
  - **M1, quick check**: with the row on, `banana-ui.log` has `aria companion: Castlevania: Aria of Sorrow`, `confirmed`,
    then rooms 6/31, 6/19 and 6/7, each with "40 items, 76 souls, 3 bosses within reach". That is exactly what
    `kiwami/tests/aria/now-49.txt` holds, worked out on the PC from the 49% save, so the device's real memory is read
    right for the mode, the room, the flags, the items and the souls. *Game companion* was on; off wasn't tried.
  - **M3, quick check**: on the user's word, for at least one item or soul. The log can't show it: it has a line only when
    a room is entered, and the counts were still the same at the last one.
  - **Skipped**: M2 (picking and dragging), M4 (a boss's fight), M5 (states), M6 (sleep), M7 (speed), M8 (BananaFront). The
    enemies' HP and the fight bit were never read from a running game.
- **25 December 2026, the final check, on the code of `3ec6e016`** (only documents changed since).
  - Passed: `make test`, `kiwami/tests/ci.sh .buildroot`, `make -C ui` with ALSA, bananad with `-Werror`, `aria-units` with
    the real ROM (1654 checks, and with the sanitizers), `aria-rules.sh --check` and `--verify` with it (417 of 417 and
    842 of 842 visited cells, 44 of 44 and 106 of 106 items picked up). Skipped for a missing tool or server: the 7z and
    RAR checks of `fetch-test.sh`, the real Grout, Romhost and RomM.
  - The hooks: one new (`main.cpp`, `gbaRunFor`), five existing lines changed; no other upstream code. The definition's
    two files are the only others.
  - The renders against `main`'s, both suites started together: 2987 in both, 74 with other pixels, and four
    files that are no pictures (the stand-in server's covers). They are the clock and Settings' pages with rows of earlier
    features, so `kiwami` before this feature was rendered too: 18 match neither, and each is a random PIN, the
    checkout's path in a text, or a highlight or sprite caught on its way. None is this feature's.
  - `bench 120` with the real ROM and the 49% save, on this PC: Map 0.18 ms average at 640x480 and 0.23 at 1024x768, Now
    0.12 and 0.23; 236 of 240 screens unchanged.
  - The image, against the one of 24 December: `rootfs.squashfs` 201 740 288 bytes, 184 320 more; `banana-ui` 6 217 464,
    340 008 more.
  - No binary file in the branch, and none of the ROM's texts (runs of three words or more) in what it adds.

## Deviations

Where the implementation turned out different from this plan, why, and what changed (dated).

- **25 December 2026, steps 1 and 13: 11 bosses, not 13.** The plan took Minotaur and Man-Eater for bosses the
  definition leaves out, because the game has a flag for each. The castle's room lists hold both only as common enemies
  (no boss parameter, no door that waits for their flags); Man-Eater is a boss in Boss Rush's own rooms alone, and the
  99% save has neither flag. A count of 13 could never pass 11, so upstream's list, mask and total stay as they are, and
  Progress lists the same 11. Agreed with the user.
- **25 December 2026, step 5: one correction, another than the three the plan names.** The Chaotic Realm's 4 items, the
  2 past the Top Floor's last boss room and Yasutsuna need none: the tool follows the realm's portals, the exits that
  lie inside a room's rectangle, and the bat's real height (16 px), which the prototype didn't. The one correction is the
  Underground Reservoir's waterfall, which only Undine with a charging form (Devil, Curly or Manticore) gets through.
  The rules name that fourth guardian choice, *charge*, for it. With it, 121 of 121 items, 417 of 417 and 842 of 842
  cells. Agreed with the user.
- **25 December 2026, step 7: the made-up game comes from a test program, not from banana-ui.** The plan had the
  headless verbs carry the made-up ROM's tables and read the progress files. `kiwami/tests/aria/fixture.cpp` writes the
  made-up ROM, its rules and copies of the game's memory as files instead, and the verbs take those: `ariapanel <screen>
  <settings.conf> <rom>`, `ariahost`, `ariafeed <memory file>`. banana-ui then holds nothing of the tests' game, and the
  SHA-1 check and the ROM's reading are run as they are on the device. Agreed with the user.
- **25 December 2026, step 14: Julius' list has ten bosses.** The plan has eleven for the castle and says nothing of
  Julius. His game ends when Graham falls (`graham.c:807` in the decompilation), so he never meets Chaos, and a count of
  eleven could never be completed. Agreed with the user.
- **25 December 2026, after the review's first round: one new hook in `main.cpp`.** The plan had none. With GBA DS on
  the Game Boy Advance list, upstream's `gbaRunFor` gives only its own companions' games the list's RetroArch line, so
  with the new row alone on the game started in GBA DS, which gets no game panel (A3). One line after upstream's asks
  the fork's dispatcher too; GBA DS chosen on the game's page still wins. The final check expects one new hook and five
  existing lines changed. Agreed with the user.
- **25 December 2026: five rounds of review, the last after the manual tests.** The workflow has two. Each round past
  them, and the order, was agreed with the user; the fifth passed.
- **25 December 2026, the final check: the renders compared with `kiwami`'s too.** `main`'s alone can't tell this
  feature's changes from the earlier ones'.
- **25 December 2026, after the review's third round: Map's side panel no longer says that a room isn't open yet (step
  9).** Loading a state where the room picked wasn't visited kept it picked, with "Not visited" and "Opens once you have
  been there", and a test expected that. It is against A16 and showed the room on a blank part of the castle, so the
  pick is now dropped and the panel is the player's own room's. With spoilers hidden no room that wasn't visited can be
  picked, so the line had no place left. Agreed with the user.

## Progress

A step is marked done in its own commit, so the commit column holds the subject (a commit can't carry its own hash).
The agent's reviews, after the last step that changes code, are in `review.md`.

| Step | Status | Commit |
|---|---|---|
| 1. Today's definition: right for this game | done | `Aria of Sorrow companion: today's definition no longer describes Dawn of Sorrow's souls` |
| 2. One dispatcher for the fork's companions | done | `Aria of Sorrow companion: the game hooks call a dispatcher outside the Game Boy companion's folder` |
| 3. The ROM's tables | done | `Aria of Sorrow companion: the ROM's rooms, items, enemies and souls` |
| 4. The game's memory, the odds and what is a spoiler | done | `Aria of Sorrow companion: the game's state read from its memory` |
| 5. The rules: a tool that walks the castle | done | `Aria of Sorrow companion: the rules of what can be reached, made from the ROM` |
| 6. What can be got now | done | `Aria of Sorrow companion: what can be got with the souls and progress so far` |
| 7. The companion on the panel: rows, takeover, Gear | done | `Aria of Sorrow companion: its pages on the game panel, with Gear` |
| 8. The map | done | `Aria of Sorrow companion: the castle map, whole and near` |
| 9. Inside a room | done | `Aria of Sorrow companion: a look inside a room` |
| 10. Now | done | `Aria of Sorrow companion: what you can get now` |
| 11. Souls | done | `Aria of Sorrow companion: the 120 souls` |
| 12. Enemies and the boss being fought | done | `Aria of Sorrow companion: the bestiary and the boss being fought` |
| 13. Progress | done | `Aria of Sorrow companion: progress and bosses` |
| 14. Julius mode and Boss Rush | done | `Aria of Sorrow companion: pages for Julius mode and Boss Rush` |
| 15. Final check | done | `Aria of Sorrow companion: the final check done` |
