# 0047 Aria of Sorrow companion: reviews

## Round 1: changes needed

25 December 2026, `e84d4a49`

**Checks**: `make ui` passed · `ui/tests/run.sh` passed · `kiwami/tests/ci.sh` passed (with `aria-units`, plain and with the sanitizers, `aria-ui.sh` at both sizes, `aria-rules.sh --check`, `aria-definition.py`, `gbpk-ui.sh`) · `bshare-test.sh` passed · `fetch-test.sh` passed, its 7z and RAR checks skipped (no `7zz`) · `make -C ui` with ALSA passed · `tools/companions/validate.py -q` passed · `sh -n` and `shellcheck` on `aria-rules.sh` and `aria-ui.sh` passed · `launchers-test.sh` 360 passed, 2 failed, the same two on `kiwami` · bananad and store not touched

**Must fix**

1. `ui/src/kiwami/aria/page_enemies.cpp:76` (called from `pages.cpp:60`): the end of a boss's fight puts back the page from before it without asking whether the mode being played now has that page. `Pages::setData` checks the page against the new mode first (`pages.cpp:56`). Enemies is a page of both the castle and Julius mode, so it passes that check, and `followFight` then sets a page the new mode doesn't have. No tab matches, and the panel is blank but for Menu and the tabs, until one is tapped. It goes wrong when a state of the other mode, with no fight on, is loaded during a fight. Seen headless with the test's own memory files:
   - `castle.ram`, a tap on Souls, `fight.ram`, `julius.ram`: `view pages:Waiting`, with only "Menu", "Map", "Enemies" and "Bosses" drawn. It stays so at the next set (`julius-hurt.ram`).
   - The other way round, `julius.ram`, a tap on Bosses, `julius-fight.ram`, `castle.ram`: the same.

   This is A16's "a state is loaded". `aria-ui.sh` changes modes only outside a fight, so it needs this case too.

   *Done*: the end of a fight goes to the mode's first page when the page from before isn't one of its own. `aria-ui.sh`'s run `loaded` has both cases, and a fight in each mode one after the other; it failed as described before the fix.
2. `ui/src/main.cpp:484`: A3 (the pages show "whether *Game companion* is on or off") isn't met when GBA DS has taken over the Game Boy Advance list. `gbaRunFor` gives a companion's game the list's own RetroArch line only for `pokemon_companion` and `game_companion`; `kiwami_aria_companion` isn't looked at. The game then starts with GBA DS's line, which gets no game panel, so the companion is never opened and nothing in the log says why. *Game companion* is off by default, so turning on only the new row is the ordinary case. Seen with the headless verb `gbarun`, on a ROM with the game's header and GBA DS's line on the list:
   - `kiwami_aria_companion = on` alone: GBA DS's `banana-play.sh` line.
   - `game_companion = on`: `/usr/libexec/banana/run-retroarch gpsp %ROM%`.

   Mending it there takes a hook the plan said wouldn't be needed, so it also belongs in *Deviations* and in `docs/FORK.md`.

   *Done*: one hook after upstream's line in `gbaRunFor`, agreed with the user, in *Deviations* and in `docs/FORK.md`. `aria-ui.sh`'s part `gbads` has the row on and off, another game, and GBA DS chosen on the game's page; the first failed as described before the fix.

**Notes**

1. `docs/FORK.md:63` and `ui/src/kiwami/kiwami.mk:35` say `aria/` includes nothing of `gbpk/`. Through another header it does: `ui/src/kiwami/aria/game.cpp:3` includes `../companions.h`, whose line 10 includes `gbpk/panel.h` (GPL-3.0); the compiler's dependency file for `game.cpp` lists it. No other file of `aria/` does. It is a note because `settings.h` already includes that header on `kiwami`. Either the text should say so, or `PanelSwitch::pending(aria::Host*)` could be declared in a small header of its own. `companions.h`, which took `PanelSwitch` over from a file with the GPL header, doesn't state its own licence; a line would settle it.

   *Done*: the two texts say what is so. A header of its own for `pending` wouldn't change it, as `game.cpp` needs `settings.h`, which includes `companions.h`. `companions.h` and `companions.cpp` state the licence `PanelSwitch` had in `gbpk/panel.h`.
2. The branch also carries eight commits that aren't this feature's: the workflow, the reviewer, the changelog so far, the older plans' status and `.workspace/ideas.md` (`37919578`, `7641e7d4`, `e6a68cc3`, `2ea78e9b`, `595727f4`, `609d1fd7`, `b9c64527`, `95cf183d`). They aren't on `kiwami`, so the pull request will bring them in; its description should say so.

   *Done* when the pull request is written: its description will list them.

**Not checked**

- Anything that needs the game's ROM: the real tables, Now's committed lists for the two saves and a new game, Now's time under 1 ms, `aria-rules.sh --verify`. `aria-units` skips its part without `ARIA_ROM`. `--check` proves which sources made `rules.txt`, not that its rules are right.
- The memory layout of the live enemies, the fight bit and Boss Rush's clock against the running game: the tests' memory is made up from the same addresses the code reads.
- The handheld: RetroArch's and BananaFront's replies, speed, touch, sleep, both boards (M1 to M8 are `not run`).
- With the row off, the renders against `main`'s: step 15 has that comparison. That nothing of the companion is opened or read then was checked in the code and by `aria-ui.sh`.
- An image build and its growth, QEMU, and the tests that need root.
- Skipped by the suites for a missing ROM, server or tool: upstream's Emerald and Unbound panel tests, Romhost, a real RomM, the real Grout, archives with a password.

## Round 2: changes needed

25 December 2026, `8869239a`

**Checks**: `make ui` passed · `ui/tests/run.sh` passed · `kiwami/tests/ci.sh` passed (with `aria-units`, plain and with the sanitizers, `aria-ui.sh` at both sizes with its new `loaded` and `gbads` parts, `aria-rules.sh --check`, `aria-definition.py`, `gbpk-ui.sh`) · `bshare-test.sh` passed · `fetch-test.sh` passed, its 7z and RAR checks skipped (no `7zz`) · `make -C ui` with ALSA passed · `tools/companions/validate.py -q` passed · `sh -n` passed on every script changed, `shellcheck` clean on `aria-rules.sh` and `aria-ui.sh` · `launchers-test.sh` 360 passed, 2 failed, the same two on `kiwami` · bananad and store not touched

**Round 1's must-fix findings**: both are fixed.

- The end of a fight goes to the new mode's first page when the page from before isn't one of its own (`ui/src/kiwami/aria/page_enemies.cpp:79`).
- With GBA DS on the list, the row alone gives the game the list's own line (`ui/src/main.cpp:486`). GBA DS chosen on the game's page still wins, and with the row off the ROM isn't read there. The hook is in *Deviations* and `docs/FORK.md`.

**Must fix**

1. `ui/src/kiwami/aria/page_souls.cpp:107` (with `:111` and `:139`): with spoilers hidden, *Show on the map* on Souls gives away a room the player has never been in. `exact` is set as soon as one of the soul's enemies has been met anywhere. The room is the first one in the ROM's order that lists the enemy, or the first within reach when that one isn't. Whether it was visited is never asked. `showOnMap` then picks that room, and the map draws its outline, place and size, on the part of the castle that is still blank. The issue says unvisited rooms stay hidden by default, the investigation that something not found shows its area and not the exact cell, and `showOnMap`'s own comment (`page_now.cpp:26`) that the room shows only "where everything is shown, or it was come to anyway".
   - When it goes wrong: an enemy is beaten in one room and also lives in another, not visited, that comes earlier in the ROM's list. A tap on its soul, then on *Show on the map*, outlines the other room, even when a visited one has the enemy too.
   - Seen headless with the tests' made-up game, spoilers hidden, enemy 24 beaten and no cell visited: the map outlines the 16 cells of the Study's room, with "Room picked, Study, Room 0, not visited" beside it.
   - `aria-ui.sh` has no case of a met enemy whose room wasn't visited.
   - *Done*: a room is told only when it was been in and what is there is known, or with *Show everything*. Of a soul's
     rooms, one that may be told goes first; with none, the area alone is lit. `aria-ui.sh`'s `unseen` has an enemy met
     elsewhere (the outline seen before the fix) and one with a second room that was visited. Found with it, and closed
     too: a room open on Map stayed open when a state of the other mode was loaded where it wasn't visited.

**Notes**

1. `ui/src/kiwami/aria/pages.cpp:60`: a state of the castle in a boss's fight, loaded during a fight of Boss Rush, doesn't bring up Enemies. `followFight` compares only the two fight bits, which are both on, and doesn't see that the mode changed. Seen headless with `rush-fight.ram`, then `fight.ram`: `view pages:Map`, and it stays there for the rest of the fight. Nothing shown is wrong and a tap on Enemies gives the boss, so it is a note.
   - *Done*: a fight of Boss Rush no longer counts as one the castle's pages already follow, so the loaded fight brings up
     Enemies, and its end the castle's page. `aria-ui.sh`'s `rushed` has it, both ways round and with Julius.
2. The pull request's description still has to list the eight commits that aren't this feature's (round 1's note 2).

**Not checked**

- Anything that needs the game's ROM: the real tables, Now's committed lists for the two saves and a new game, Now's time under 1 ms, `aria-rules.sh --verify`. `aria-units` skips its part without `ARIA_ROM`. `--check` proves which sources made `rules.txt`, not that its rules are right. `aria-rules.cpp` was only read in part.
- The memory layout of the live enemies, the fight bit and Boss Rush's clock against the running game: the tests' memory is made up from the same addresses the code reads.
- The handheld: RetroArch's and BananaFront's replies, speed, touch, sleep, both boards (M1 to M8 are `not run`).
- With the row off, the renders against `main`'s: step 15 has that comparison.
- An image build and its growth, QEMU, and the tests that need root.
- Skipped by the suites for a missing ROM, server or tool: upstream's Emerald and Unbound panel tests, the real Pokémon ROM's checks, Romhost, a real RomM, the real Grout, archives with a password, file operations on FAT32 and exFAT (not root).

This is the second round and a must-fix finding remains: the author stops here and hands over to the user.

## Round 3: changes needed

25 December 2026, `2cc0dd3d`

**Checks**: `make ui` passed · `ui/tests/run.sh` passed · `kiwami/tests/ci.sh` passed (with `aria-units`, plain and with the sanitizers, `aria-ui.sh` at both sizes with its new `unseen` and `rushed` runs, `aria-rules.sh --check`, `aria-definition.py`, `gbpk-ui.sh`) · `bshare-test.sh` passed · `fetch-test.sh` passed, its 7z and RAR checks skipped (no `7zz`) · `make -C ui` with ALSA passed · `tools/companions/validate.py -q` passed · `sh -n` passed on every `.sh` changed, `shellcheck` clean on `aria-rules.sh` and `aria-ui.sh` · `launchers-test.sh` 360 passed, 2 failed, the same two on `kiwami` · bananad and store not touched

**Round 2's findings**: both are fixed.

- *Show on the map* on Souls tells a room only when it was been in and what is there is known, or with *Show everything* (`ui/src/kiwami/aria/page_souls.cpp:97`). A room that may be told goes before one whose area alone may.
- A castle's or Julius' fight loaded during one of Boss Rush brings up Enemies, and its end gives back the page before (`ui/src/kiwami/aria/pages.cpp:61`).

**Must fix**

1. `ui/src/kiwami/aria/pages.cpp:65` (drawn at `page_map.cpp:157`, `:234`, `:297` and `:308`): the room picked on Map outlives the state it was picked in. When the state changes, only the room that is open (`roomOpen`) is checked against the new one; `mapRoom` never is. This is A16's "nothing of the state before stays". With spoilers hidden it also shows what round 2's must-fix was about: the outline, place and size of a room on a part of the castle that is still blank. Both cases were seen headless with the tests' made-up game, spoilers hidden:
   - A room is picked on Map, then an earlier state or another slot is loaded where it wasn't visited (`castle.ram`, a tap on the Study's room, `new.ram`). The map, with no visited cell on it, outlines the room's 16 cells, with "Room picked, Study, Room 0, not visited" beside it. *Zoom in* then centres on that room instead of the player, and names it.
   - No state has to be loaded: with the map zoomed in, *Look inside* in the Chaotic Realm picks the realm's room (`page_room.cpp:51`), and it stays picked back in the castle (`castle.ram`, *Zoom in*, `realm.ram`, *Look inside*, *Map*, `castle.ram`). The near view names "Chaotic Realm, room 0" and is centred on a place below the castle's map, not on the player (A6). The whole view's side panel says "Room picked, Chaotic Realm, not visited" instead of where the player is.

   `canOpen(mapRoom)` alone would mend the first case, and the second only while spoilers are hidden: with *Show everything* it is true for the realm's rooms too. `aria-ui.sh`'s runs `shut` (line 207) and `unseen` (line 252) expect "Room 0, not visited" after such a load, so those lines change with the fix. No run has the realm's case.

   *Done*: with each state the room picked is checked as the open one is, and the realm's room isn't kept outside the realm,
   whatever is shown. `shut` and `unseen` now expect the player's own room (agreed with the user), `shut` also the very
   picture of a save that was never elsewhere; `realmback` has the realm's case, with spoilers hidden and with *Show
   everything*. The side panel's "Opens once you have been there" could no longer show, and is gone (*Deviations*).

**Notes**

1. `ui/src/kiwami/aria/pages.cpp:40`: Souls isn't drawn again when only the visited cells changed, but since `568f606b` its *Show on the map* button depends on them, and keeps the room and the choice of its last drawing. It takes a state with the same HP, MP, experience, gold, souls and beaten enemies, so it is rare. Seen headless with `met.ram` and a copy of it with the Study's room visited: loading the first after the second draws nothing, and the button then outlines the room not visited. The other way round it lights the area alone for a room that was visited. Working the room out at the tap would do.
   - *Done*: it is worked out at the tap. `aria-ui.sh`'s `stale` has both ways round.
2. The pull request's description still has to list the eight commits that aren't this feature's (round 1's note 2).

**Not checked**

- Anything that needs the game's ROM: the real tables, Now's committed lists for the two saves and a new game, Now's time under 1 ms, `aria-rules.sh --verify`. `aria-units` skips its part without `ARIA_ROM`. `--check` proves which sources made `rules.txt`, not that its rules are right. `aria-rules.cpp` was read in part: its movement, gates and graph, not its corrections and checks against the saves.
- The memory layout of the live enemies, the fight bit and Boss Rush's clock against the running game: the tests' memory is made up from the same addresses the code reads.
- The handheld: RetroArch's and BananaFront's replies, speed, touch, sleep, both boards (M1 to M8 are `not run`).
- With the row off, the renders against `main`'s: step 15 has that comparison.
- An image build and its growth, QEMU, and the tests that need root.
- Skipped by the suites for a missing ROM, server or tool: upstream's Emerald and Unbound panel tests, the real Pokémon ROM's checks, Romhost, a real RomM, the real Grout, archives with a password, file operations on FAT32 and exFAT (not root).

This is the third round and a must-fix finding remains: the author stops here and hands over to the user.

## Round 4: changes needed

25 December 2026, `55fabaf8`

**Checks**: `make ui` passed · `ui/tests/run.sh` passed · `kiwami/tests/ci.sh` passed (with `aria-units`, 550 checks plain and again with the sanitizers, `aria-ui.sh` at both sizes with its new `stale` and `realmback` runs, `aria-rules.sh --check`, `aria-definition.py`, `gbpk-ui.sh`) · `bshare-test.sh` passed · `fetch-test.sh` passed, its 7z and RAR checks skipped (no `7zz`) · `make -C ui` with ALSA passed · `tools/companions/validate.py -q` passed · `sh -n` passed on every `.sh` changed, `shellcheck` clean on `aria-rules.sh` and `aria-ui.sh` · `launchers-test.sh` 360 passed, 2 failed, the same two on `kiwami` · bananad and store not touched

**Round 3's findings**: both are fixed as they were described.

- The room picked on Map is dropped with a state where it can't be opened, and the realm's room outside the realm, whatever is shown (`ui/src/kiwami/aria/pages.cpp:69`).
- *Show on the map* on Souls is worked out at the tap (`ui/src/kiwami/aria/page_souls.cpp:38`).

**Must fix**

Both are small, and neither gives anything away. They are here because of A16's "nothing of the state before stays", and because the panel then shows something wrong.

1. `ui/src/kiwami/aria/pages.cpp:68` and `page_room.cpp:89`: with *Show everything*, the realm's room that is open outlives the realm, and is called "Not visited". The new check on the realm covers `mapRoom` only. `roomOpen` still asks `canOpen` alone, which is always true with *Show everything*.
   - Seen headless with the tests' made-up game, *Show everything*: `realm.ram`, *Look inside*, `castle.ram`. The view stays `pages:Room`, with "Chaotic Realm, room 0" and "Not visited, 1 item left" instead of the castle's map, until *Map* is tapped.
   - The label is also wrong without leaving the realm (from the code; the made-up game has one realm room). `seen` is `here || roomSeen(roomOpen)`, and the visited cells don't cover the realm's rows. The room just left would turn to "Not visited" when the player walks into the next one with the page open. The exits' line in the same function already leaves "not visited" out in the realm.
   - `realmback` taps *Map* before the castle is loaded, so it doesn't see this.
   - *Done*: `canOpen` says no to a realm's room outside the realm, so neither the room open nor the one picked outlives it.
     In the realm, a room left says nothing of having been visited, as the game's map doesn't have it. `aria-ui.sh`'s
     `realmopen` has both, with a second realm room in the made-up game.
2. `ui/src/kiwami/aria/page_map.cpp:97`: the area lit on Map in Soma's game stays lit in Julius' mode, where nothing says what it is and nothing can put it out. `mapArea` is only ever set (`page_map.cpp:285`, `page_now.cpp:32`), never cleared, and Julius' map has no list of areas.
   - Seen headless: `castle.ram`, a tap on "Study" in the list, `julius.ram`. The Study's cells are in the lighter colour the player's own area has no part in; the same state loaded on its own draws them plain.
   - The same happens within the castle once the lit area has nothing left to get. Its row goes, and when the list is empty nothing can put the light out (`castle.ram`, the tap, `everything.ram`).
   - No run of `aria-ui.sh` has an area lit when the state changes.
   - *Done*: the light goes out when nothing is left to get in the area, and with another state: one of another mode, or
     one where a cell visited before no longer is, which a game under way never does. `aria-ui.sh`'s `others` has these.
     What else the pages keep from one state to the next was gone through as well: only these, and note 1's, were wrong.

**Notes**

1. `ui/src/kiwami/aria/page_map.cpp:297`: once dragged, the near view stays where it was when another state is loaded. Seen headless: `castle.ram`, *Zoom in*, a drag to the lower right, `new.ram`. The view is blank, without the player, until *Zoom out* and *Zoom in*. Staying put while the player walks is meant and tested (`still`). A state in another mode, or one where the room picked was dropped, could go back to following the player.
   - *Done*: it does with another state, known as above, whether a room was picked or not (`others`).
2. `ui/src/kiwami/aria/page_room.cpp:46`: the comment still says that the map's side says a room isn't open yet. That line went with `040c24e3`.
   - *Done*, in the first finding's commit.
3. The pull request's description still has to list the eight commits that aren't this feature's (round 1's note 2).

**Not checked**

- Anything that needs the game's ROM: the real tables, Now's committed lists for the two saves and a new game, Now's time under 1 ms, `aria-rules.sh --verify`. `aria-units` skips its part without `ARIA_ROM`. `--check` proves which sources made `rules.txt`, not that its rules are right. Of `aria-rules.cpp` this round read the second half: the sets tried, the corrections, the file written and the checks against the saves. It didn't read the movement again.
- The memory layout of the live enemies, the fight bit and Boss Rush's clock against the running game: the tests' memory is made up from the same addresses the code reads.
- The handheld: RetroArch's and BananaFront's replies, speed, touch, sleep, both boards (M1 to M8 are `not run`).
- With the row off, the renders against `main`'s: step 15 has that comparison.
- An image build and its growth, QEMU, and the tests that need root.
- Skipped by the suites for a missing ROM, server or tool: upstream's Emerald and Unbound panel tests, the real Pokémon ROM's checks, Romhost, a real RomM, the real Grout, archives with a password, file operations on FAT32 and exFAT (not root).

This is the fourth round and must-fix findings remain: the author stops here and hands over to the user.

## Round 5: passed

25 December 2026, `7ad64427`

**Checks**: `make ui` passed · `ui/tests/run.sh` passed · `kiwami/tests/ci.sh` passed (with `aria-units`, 550 checks plain and again with the sanitizers, `aria-ui.sh` at both sizes with its new `realmopen` and `others` runs, `aria-rules.sh --check`, `aria-definition.py`, `gbpk-ui.sh`) · `bshare-test.sh` passed · `fetch-test.sh` passed, its 7z and RAR checks skipped (no `7zz`) · `make -C ui` with ALSA passed · `tools/companions/validate.py -q` passed · `sh -n` passed on every `.sh` changed, `shellcheck` clean on `aria-rules.sh` and `aria-ui.sh` · `launchers-test.sh` 360 passed, 2 failed, the same two on `kiwami` (run there too) · bananad and store not touched

**Round 4's findings**: both must-fix findings and the first two notes are fixed.

- A room of the realm can be neither open nor picked outside the realm, whatever is shown, and one just left in the realm is no longer called "Not visited" (`ui/src/kiwami/aria/page_room.cpp:41`, `:99`).
- The area lit goes out with another state, and when its last item or soul is got. The near view follows the player again with another state (`ui/src/kiwami/aria/pages.cpp:69`).

Beyond the suites, two things were tried headless with the tests' made-up game:

- One state loaded after another, with an area lit, a room picked, a room open, Now on one area, or the near view dragged: 19 first states and 11 second ones, with spoilers hidden and with *Show everything*. What stayed was a room visited in the new state too, a light or a dragged view where the new state has every cell of the old one, and note 2's. The first two are as the plan and the code's comments have it.
- Six runs of 500 random taps, drags and loaded states on a build with the address and undefined behaviour sanitizers: no error reported.

**Notes**

1. `ui/src/kiwami/aria/page_now.cpp:32`: *Show on the map* on Souls also lights an area that has nothing left to get. That area has no row in Map's list, and the new check at `pages.cpp:76` puts a light out only when the count falls to nothing while it is lit. If the list is empty, nothing on the panel puts it out until another state is loaded or the mode changes. Seen headless: `everything.ram`, Souls, the first guardian soul, *Show on the map*. The Study stays in the lighter colour after a tap elsewhere on the map and after going to Now and back. The player asked for that light and it says nothing wrong, so it is a note.
   - *Not changed*: nothing shown is wrong, and a change of code now would need another review. Kept in `.workspace/ideas.md`.
2. `ui/src/kiwami/aria/pages.cpp:72`: another state puts out the area lit on Map, but Now stays on the one area it was opened for (`nowArea`). Seen headless: `castle.ram`, two taps on "Study" in Map's list, `new.ram`. Now says "Study", "0 items and 0 souls within reach" and "Nothing here for now", though the new state has something to get in the Castle Corridor. The title names the area and *All areas* is beside it, so nothing shown is wrong. Going back to all areas with another state would match what Map does now.
   - *Not changed*: as note 1.
3. The pull request's description still has to list the commits that aren't this feature's (round 1's note 2). They are nine now, with `8872d536`.

**Not checked**

- Anything that needs the game's ROM: the real tables, Now's committed lists for the two saves and a new game, Now's time under 1 ms, `aria-rules.sh --verify`. `aria-units` skips its part without `ARIA_ROM`. `--check` proves which sources made `rules.txt`, not that its rules are right. Of `aria-rules.cpp` only the first part was read this round.
- The device's log behind M1's and M3's outcomes: it isn't in the branch. The counts the plan quotes from it (40 items, 76 souls, 3 bosses) are those of `now-49.txt`.
- The memory layout of the live enemies, the fight bit and Boss Rush's clock against the running game: the tests' memory is made up from the same addresses the code reads, and M4 was skipped.
- The rest on the handheld: picking and dragging with a finger, states, sleep, speed and BananaFront (M2 and M5 to M8 are `skipped`), and the RG DS.
- With the row off, the renders against `main`'s: step 15 has that comparison.
- An image build and its growth, QEMU, and the tests that need root.
- Skipped by the suites for a missing ROM, server or tool: upstream's Emerald and Unbound panel tests, the real Pokémon ROM's checks, Romhost, a real RomM, the real Grout, archives with a password, file operations on FAT32 and exFAT (not root).
