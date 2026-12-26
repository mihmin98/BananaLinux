# The Game Boy Pokémon companion

**Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy**

The kiwami fork's companion for Pokémon Red, Blue, Yellow, Gold, Silver and Crystal on the Game Boy and Game Boy
Color: while one of them plays on one panel, the other shows the pages upstream's companion shows for the Game Boy
Advance and DS games (Battle, Party, Team, Here, Map, Guide, Dex, Log). It is the fork's own, not upstream's, and is
off by default. Its investigation and plan are in `.workspace/0028-gb-pokemon/`, and the ROM hacks' in
`.workspace/0030-gb-pokemon-hacks/`.

The games are the English retail releases: Red, Blue and Yellow (USA, Europe), Gold and Silver (USA, Europe), Crystal
(USA, USA and Europe rev 1, Australia); two ROM hacks read as the games they patch, Fast Red and Fast Blue (v1.0),
whose patch moves nothing the companion reads; and four ROM hacks read as games of their own, sixteen releases:
Crystal Legacy (v1.3.1), Yellow Legacy (v1.0.10), PureRed, PureBlue and PureGreen (v2.7.6 and v2.7.7), and Crystal
Clear (v2.5.11 and v2.6.0, each in four builds) (*The ROM hacks*). A release is told by the whole file's SHA-1.

## Beside PokeDaisy's own app

Since upstream's 0.8.0 work (`d83a163`) the image also has PokeDaisy itself: its Linux build, started from its app
tile (`run-pokedaisy`), with its own emulator, and its companion on the bottom panel, for Game Boy, Game Boy Color,
Game Boy Advance and DS games. It is a separate program, and the two are separate ways to play:

- **The companion** runs inside RetroArch's game panel, so the game has RetroArch's saves (`/data/saves`) and states,
  RetroAchievements, the shaders, the fork's cores (SameBoy) and the ROM hacks above.
- **PokeDaisy's app** finds its games in the same ROM folders, but keeps its saves, states and settings in its own
  folder, `/data/apps/pokedaisy` (`saves/`, `states/`).

**The saves aren't shared**: a game played in PokeDaisy's app and the same ROM started from the library (RetroArch,
with the companion) each have their own save, and neither shows the other's progress. Pick one for a playthrough.
The companion stays the fork's and is still developed (`.workspace/follow-ups.md`, 5).

## PokeDaisy, and the licence

PokeDaisy (`lidor30/pokedaisy`, pinned at `135ac809`, 1.5.0.1) is an Android companion for the same games. It is
GPL-3.0 with an additional term under section 7(b): whoever conveys it, or a work based on it, keeps the line above in
a `NOTICE` kept with the source, in the work's README or equivalent documentation, and where the work shows credits.

The fork takes from PokeDaisy:

- **Its data**: the games' RAM addresses, the releases' SHA-1s, its guide tables' structure and its own words,
  extracted by a script (below), for the six games into the image and for every mainline game PokeDaisy supports into
  the reference data (*PokeDaisy's reference data*, below), which isn't in the image. Nothing of the games' own
  content: their names, text and tables are read from the player's ROM at run time, as upstream's companions do.
- **Its readers' design**: the companion's C++ (`ui/src/kiwami/gbpk/`) follows PokeDaisy's Kotlin readers.

So the companion's sources and data are GPL-3.0 with PokeDaisy's 7(b) term, and **the fork's banana-ui, which links
them, is a GPL-3.0 work as a whole**: it is offered with its source (this repository), and none of the companion's
code can go to upstream, which is MIT. Banana's MIT code is compatible with that.

Where the attribution is:

- `NOTICE` and `LICENSE` (PokeDaisy's GPL-3.0 text) beside every GPL-3.0 folder: the image's
  `/usr/share/banana/companions/gb-pokemon/` (`kiwami/rootfs/usr/share/banana/companions/gb-pokemon/`),
  `ui/src/kiwami/gbpk/` (every source there also starts with the GPL-3.0 header and the attribution line),
  `kiwami/tests/gbpk/` and `kiwami/data/pokedaisy/`.
- This file, the fork's documentation of the companion.
- Settings > System > Credits: `kiwami/post-build.sh` adds the line under *Thanks* in the image's
  `/etc/banana/credits.txt`, once, and stops the build if that file has no `[Thanks]` section.
- `kiwami/DEPENDENCIES.md`.

## Where the data comes from

Three sources, each read by its own script into files that are committed, so a build needs none of them:

- **PokeDaisy**, by `kiwami/tools/pokedaisy-extract.py`: the RAM addresses in its readers' configs (`Gen2Reader.kt`'s
  `Gen2Config` and `Gen1Reader.kt`'s `Gen1Config`, read by a small evaluator of their named arguments,
  `wramx(bank, addr)` and `.copy(...)`; Gen I's English configs only, checked by their `language`), Crystal's
  guide RAM (`GuideCrystalGen.kt`), Crystal's and Crystal Legacy's guides and Red's, Blue's, Yellow's and Yellow
  Legacy's (*The guides*: `GuideCrystal.kt`,
  `GuideGen1.kt` and the tables they read), the ROM tables its Pokédex reads (`Gen2Dex.kt`,
  `Gen2Art.kt`, and `Gen1Dex.kt`'s English `GEN1_DEX_RED` and `GEN1_DEX_YELLOW`: the base stats, Mew's apart in Red
  and Blue, the pages, the palettes, and the Pokédex's RAM; the fields its other releases change checked to be their
  defaults; its front pictures' banks checked against pret's, `Gen1Art.kt`'s town map tables), and the releases'
  SHA-1s (`GameTitles.kt`). The configs' fields that are the games' tables (landmarks, gender ratios, TM items, Gen I's
  internal species order) or PokeDaisy's own features (its battle buttons' cursor columns, its fonts, party icons and
  the colours it sampled from an emulator) are left out by name; a field it can't read fails the run, listed under
  `unread:`.
- **pret's disassemblies** (`pret/pokecrystal`, `pret/pokegold`, and for Red, Blue and Yellow `pret/pokered` and
  `pret/pokeyellow`), and the ROM hacks' forks of them built by the user (*The ROM hacks*), by
  `kiwami/tools/pret-extract.py`, into `kiwami/tools/gbpk-extra.json`: what PokeDaisy doesn't
  have (Gen II's badges, the daycare, the roamers, the stat stages, the event flags, the ROM tables' offsets, Gen I's
  hidden events),
  and each release's SHA-1 (`roms.sha1`) and ROM header (the title and game code its Makefile gives `rgbfix`).
  `kiwami/tools/gbpk-symbols.txt` lists every value taken: an address is looked up in the release's `.sym` on the
  repository's `symbols` branch (a hack's in its build's `.sym`), a constant evaluated from its `constants/*.asm` file
  (rgbds' `const` macros, `DEF` and `REDEF`, the `NAME EQU value` and `name: MACRO` of rgbds before 0.6, which the
  older hacks build with, a structure's `rsreset` and `rb`/`rw` offsets, a name made with a number,
  `HM{02d:HM_VALUE}_MOVE`, and the file's own `MACRO`s; an `ASSERT` is passed over; a `DEF` naming a symbol the file doesn't define, one from `hardware.inc` or a move in an item's alias, is set
  aside, and stops the run only when it is the one asked for, and so is a `DEF` whose name is made with such a
  symbol, `toggle_constants.asm`'s `TOGGLEMAP{\1}_ID` by a map's id). pret publishes no licence; only these facts about the retail ROMs are taken, none of its code
  or tables, as PokeDaisy's own `NOTICE` describes its use of them.
- **The player's ROMs**, for a hack that publishes no source (Crystal Clear), by `kiwami/tools/gbpk-port.py`, into
  `kiwami/tools/gbpk-port.json`, which `pokedaisy-extract.py` merges into its data file with PokeDaisy's configs for
  each of its versions (`PORTED`; a value both give must agree): pret's symbols for the retail build the hack was made from (`pokecrystal11.sym`,
  Crystal rev 1) ported into each of its builds through the code that uses them, PokeDaisy's `scripts/port_gen1.py`
  method (the script is the fork's own, GPL-3.0 as the companion). The hack's lines in `gbpk-symbols.txt` are its
  base game's, which name the symbol, and lines of its own that name another method where the votes don't do, each
  with its routine in a comment:
  - **the votes** (by default): each use of the symbol in Crystal's code (`ld a,[nn]`, `ld hl,nn`, `call`, ...; a ROM
    symbol's only in its own bank's code or beside an `ld a,BANK`), the 10 bytes each side of it (the other 16-bit
    operands masked) found once in the build, votes for the operand there and its bank. Two votes at least, any other
    value under an eighth of the winner's, or the run fails listing every value;
  - **`port.data`**: a table the hack kept, found by Crystal's bytes, once (the Pokémon's names and the moves whole,
    so their counts are Crystal's: `port.same`; the type chart whole, so its types are: `types from crystal`);
  - **`port.code`**: a pattern of the build's own bytes (`{addr}`, `{bank}`, `{byte}` or `{hi}` the value), found
    once. Where it is Crystal's code it must be found in Crystal too, giving Crystal's own value: it is then the code
    that uses the symbol. Where the hack rewrote the code (its wild Pokémon, fishing, trees and trainers moved to
    other banks and read in other ways) it is the hack's own code;
  - **`port.count`**: a table's length, up to the lowest of its pointers (its landmarks, as many as come before the
    first name: Crystal's 96 by the same rule);
  - **`port.fixed`**: a layout of the hack's own that its code holds in its shape rather than in a byte (a fishing
    group's six `add hl,de`, a party type's `bit 4,a`): the line gives the value, kept only if the pattern of that code
    is found once in each build;
  - **`port.trainer`**: a trainer class, the build's whose name (`TrainerClassNames`) and first trainer's name are those
    of Crystal's class, compared in the two ROMs and found in one class of the build (its gym leaders, Elite Four and
    Champion for its guide).

  Its items are Crystal's, found by their names in each ROM's `ItemNames`. The builds of a version (its Standard
  Colors and Color Filter, each with and without SGB Mode) must agree on every value; where the two versions differ
  (the move descriptions and the evolutions' pointers) each release has its own. `SOURCES`' `[port]` names the ROMs by
  their SHA-1s, and `--check` without them verifies the output by its hash. Only addresses, ids and the header are
  taken, as from pret.

What PokeDaisy and pret agree on is checked: every address PokeDaisy gives is also looked up in pret's symbols and must be the
same, a game's releases (Crystal's three) must agree on every address, and PokeDaisy's SHA-1s for a game must be
pret's. Each value in a data file says where it came from (`src`: `pokedaisy`, `pret (<symbol>)`, or both).

`SOURCES`, in the image's folder, has a section for each script: the commits read, and the SHA-256 of every file read
(`in`) and written (`out`).

### Running the extraction again

With PokeDaisy and the four pret repositories cloned beside each other (`~/Documents/Projects/pokedaisy`,
`~/Documents/Projects/pret/<name>`), each pret clone with its `symbols` branch
(`git clone https://github.com/pret/<name>`, then `git fetch origin symbols:symbols`), and each ROM hack's built at
its release's tag beside them (*The ROM hacks*):

```sh
python3 -I kiwami/tools/pret-extract.py ~/Documents/Projects/pret          # first: gbpk-extra.json, SOURCES' [pret]
python3 -I kiwami/tools/gbpk-port.py ~/Documents/Projects/pret ~/gb-companion/roms   # gbpk-port.json, [port]
python3 -I kiwami/tools/pokedaisy-extract.py ~/Documents/Projects/pokedaisy   # the data files, LICENSE, [pokedaisy]
```

`gbpk-port.py` finds Crystal rev 1 and the hack's builds in the ROMs' folder and its subfolders one level down by
their SHA-1s, and prints each value with how it was found. `--self-test` runs its methods on made-up ROMs.

`pokedaisy-extract.py` refuses a checkout at another commit than its `PIN` unless `--any-commit` is given; taking in a
newer PokeDaisy is changing `PIN`, running it, and reading the diff. Each script with `--check` and its checkout
writes to a temporary folder and compares with what is committed; with `--check` alone (as `kiwami/tests/ci.sh` runs
them) it verifies the committed files against `SOURCES`' hashes, and `pret-extract.py` that every line of
`gbpk-symbols.txt` has its value (`gbpk-port.py` that every line of a ported game's has). A re-run is byte for byte
the same.

```sh
python3 -I kiwami/tools/pokedaisy-extract.py ~/Documents/Projects/pokedaisy --reference   # kiwami/data/pokedaisy/
```

writes the reference data (below) and its `SOURCES`; `pokedaisy-extract.py --check`, with or without the checkout,
covers it too.

### Taking in a newer PokeDaisy

1. Check the new commit out in the PokeDaisy clone, and change `PIN` in `kiwami/tools/pokedaisy-extract.py`.
2. Run the script three ways: `<checkout>` (the image's data files), `<checkout> --reference` (the reference data), then
   `--check` alone. A run that stops names what it can't read (`unread:`): a config field, a guide's boss or rule of
   a new shape. Each is either taken (a new key in the data files, which the C++ then reads or not) or left out by
   name with why, never dropped silently.
3. Read the diff: `git diff kiwami/rootfs/usr/share/banana/companions/gb-pokemon/ kiwami/data/pokedaisy/`. An address
   that moved is a fix PokeDaisy made, or a disagreement with pret's, which the script refuses; a milestone or a
   hidden item that changed shows in the guides; the reference data's `README.md` shows what is newly left out.
   `SOURCES` records the commit and every file's hash, so the diff of its `in` lines names the PokeDaisy files that
   changed.
4. If PokeDaisy's RAM captures changed (`app/src/test/resources/fixtures/`), copy its English ones into
   `kiwami/tests/gbpk/fixtures/` as they are, and update `gbpk-units.cpp`'s expected values from their READMEs.
5. Run the tests (*The tests*), with `GB_ROMS` and the checkout given to `gbpk-roms.sh`, and change
   `kiwami/DEPENDENCIES.md`'s PokeDaisy row (its version, commit and date) in the same commit.

pret's four repositories are taken in the same way: their commits are `SOURCES`' `[pret]` lines, `pret-extract.py` is
run first, then `pokedaisy-extract.py`, as its data files merge `gbpk-extra.json`.

## PokeDaisy's reference data

`kiwami/data/pokedaisy/` holds what PokeDaisy knows about every mainline game it supports, English releases only: Red
and Blue, Yellow, Gold and Silver, Crystal, Ruby and Sapphire, Emerald, FireRed and LeafGreen, Platinum, HeartGold and
SoulSilver, Black and White, Black 2 and White 2 (PokeDaisy has no Diamond or Pearl). Nothing reads it: it is there to
compare with, for this companion's ROM reader now and upstream's GBA and DS companions later, and it isn't copied into
the image (`kiwami/` puts only `kiwami/rootfs/` there; `kiwami/tests/ci.sh` checks no `pokedaisy` path is in it). Its
`README.md`, written by the script, is the index: each game's folder and what each file holds, and *Not extracted*,
every value the script met and left out, with why.

A folder a game, five files at most:

- `releases.json`: the SHA-1s `GameTitles.kt` gives the game's English releases, with their titles.
- `ram.json`: the reader's configs by PokeDaisy's name, every field (its defaults too): `Gen1Config`, `Gen2Config`,
  the Gen III `NativeConfig`s of `gamedata/gen3/retail/*.toml`, `Gen4Config`, `Gen5Config`.
- `rom.json`: the ROM tables' records: Gen I's and Gen II's Dex and Art tables, a Gen III config's Pokédex, guide,
  trainer card and field items' records and the family's TOML records (`gamedata/gen3/records/`), a DS game's Pokédex
  record.
- `guide.json`: the hand-written guides' bosses (title, place, the flag that marks them beaten, the trainer ids;
  `by_code` names what PokeDaisy works out from the save, a team by the starter or a boss done by any of several
  flags), the generated boss tables without their teams, the areas' items, gifts and trades by place, kind, id, flag,
  count and the species a trade wants, and the guides' int constants (flags, items, vars, RAM).
- `text.json`: PokeDaisy's own words: its guide pages (the tips, and WHERE IS, each entry titled by what it is about)
  and the descriptions of Yellow's items it wrote itself.

The Kotlin is evaluated, not matched by patterns: `pokedaisy-extract.py` has a small interpreter of the Kotlin these
files use (constructors with defaults and secondary constructors, `.copy()`, top-level, local and object members,
helper functions with an expression or a block body, `vararg`, trailing lambdas, `if`/`else` on a parameter, string
templates and `.format()`, `.let { }`), so `fireRedGuide(leafGreen = true)` gives LeafGreen's own pages and
`ptGym(...)` its boss's flag. What can't be evaluated is code run on the save (a `when`, a lambda reading its flags):
it is left out and listed. The Gen III TOML is read with Python's `tomllib`, each config over its base, with its
schema's defaults; a name it gives that is one of PokeDaisy's Kotlin values is evaluated there, and a Kotlin value
naming a TOML record takes the record.

Left out by rule: the games' tables (species order, gender ratios, growth rates, TM items and moves, landmarks, a
regional Pokédex's order), the text in a config (a region's name, a boss's, PokeDaisy's file names: any string but its
own identifiers), PokeDaisy's tables of ids in files the script doesn't read (map places, item pockets, fly spots, town
maps) and the bytes it copied from a ROM (Platinum's town map grid), a boss's team, an area's sub-map name, PokeDaisy's
hacks and its other languages. The bosses' titles and places stay, as the guides name their bosses by them, and
PokeDaisy's own words stay whole, though they name what they talk about: `kiwami/tests/ci.sh` scans every other file
(and the image's data) for twenty of the games' species, move and item names, the guides' boss and place names aside,
and finds none.

## Which game a ROM is

`ui/src/kiwami/gbpk/games.cpp`, when a game starts from Game Boy or Game Boy Color with the system's row on
(*On the game panel*):

1. The ROM's first 0x150 bytes are read: the file, or the first `.gb`/`.gbc` in a `.zip` or `.7z` in name order (as
   RetroArch takes it; a `.7z` through the fork's LZMA SDK reader, `ra7z.cpp`, not `7zz`).
2. Its header's title (0x134) is matched against each data file's `header_title`, which gives every game that has it:
   a ROM hack keeps its base game's title, so `PM_CRYSTAL` can be Crystal, Crystal Legacy or Crystal Clear. The log
   names them, the retail game first (`gb companion: Crystal (or Crystal Legacy, Crystal Clear)`). Another title: no
   companion, nothing else read. The title fills 16 bytes on the first cartridges and 11 when a game code follows (the
   Game Boy Color games', whose releases have a `code`); a shorter one, or one of a game without a code, ends with a 0,
   so `PM_CRYSTALX` isn't Crystal and `POKEMON REDX` isn't Red.
3. The whole file's SHA-1 picks the game: the one whose `releases` have it (`confirmAny`, on the host's loading
   thread, which reads the ROM once). Another SHA-1, a known title (a European Yellow, a ROM hack or a version of one
   no data file lists, a bad dump): "Not supported", logged with every title it could have been (`gb companion:
   Crystal or Crystal Legacy: not a release the companion knows (sha1 ...)`), and nothing is read from the game's
   memory.

The games are values of upstream's `nds::Gen` and `nds::GameId` (`gbpk.h`: `GEN_I` 16, `GEN_II` 17, `RED` 100 to
`CRYSTAL` 105, and the ROM hacks from `CRYSTAL_LEGACY` 106 to `CRYSTAL_CLEAR` 111), so upstream's model, session and
pages take them unchanged. Where the code differs by game, it asks the retail game whose engine a hack is
(`baseGame`: Crystal's caught data for Crystal Legacy and Crystal Clear, Yellow's Pikachu's friendship for Yellow
Legacy). Names are decoded from the games' English
character set, pret's `constants/charmap.asm` (`text.cpp`), the only reference this feature uses for the games' rules
and layouts (Bulbapedia refuses automated access).

## On the game panel

**Settings > Other systems > Second screen** has two rows after upstream's Pokémon companion, **Pokémon: Game Boy**
and **Pokémon: Game Boy Color** (`kiwami_pokemon_companion_gb` and `_gbc` in `settings.conf`, Off by default). A game
follows the row of the system it was started from, not its cartridge's kind: Crystal started from Game Boy needs the
Game Boy row. Upstream's **Challenge mode** row (`gba_challenge`) applies to it too. The rows' labels, help and hints
are English in every language: they have no entry in `ui/assets/lang/`.

When a game starts (`ui/src/kiwami/gbpk/game.cpp`, from `main.cpp`'s `kiwami:` hooks through
`ui/src/kiwami/companions.cpp`), the companion opens if the game
panel is on, the system is `gb` or `gbc`, its row is On, neither upstream's Pokémon companion nor its game companion
took the game (a definition of the user's own for it wins), and the header names one of the six. Only then is the
ROM's header read; with the rows Off nothing of the fork's runs. It makes RetroArch's reply pipe as upstream does
(`/run/banana/retroarch.out`) and logs `gb companion: <title>`. The game panel's pages are upstream's, on the panel's
screen with its menu one tap away in the corner, as for a GBA game (`panel.cpp`: Settings' `gbaPanel` is a
`PanelSwitch`, `ui/src/kiwami/companions.h`, holding upstream's panel and this one). As in a GBA game, F shows the menu, where its combos are listed
(upstream's), and the Back button beside F switches between the menu and the pages: a `kiwami:` line in
`Settings::gameButton` (`settings_gamepanel.cpp`), for the fork's panel alone. A Game Boy game has no use for Back, so
it has no Buttons row as the GBA's has. Fast-forward is R2 alone in the Game Boy games (upstream's template,
`ra_btn_r2.gb` and `.gbc`), so F isn't needed for it and the pages stay up.

`host.cpp` reads the whole ROM on a thread (the game in a `.zip` or `.7z` too), checks its SHA-1, then its tables, and
logs `gb companion: <title> (<release>) read in <N> ms`. Only then does the memory reader open: a ROM it doesn't know
shows "Not supported" alone and is never asked anything. The rules go to the game's generation (`rules on`), and back
to upstream's when the game ends (`rules off`). Upstream's `nds::SessionThread` keeps the journey log and the seen
notices in `/data/banana/cache/gb-companion/`, as the GBA's are kept in `cache/gba-companion/`; a battle's start shows
the Battle page and its end the Party page. Gen II's badges go to the rules with each state, for the badge boosts. The
Guide page's milestones and the Here page's hidden items are *The guides*.

`kiwami/tests/gbpk-ui.sh` (in `ci.sh` when banana-ui is built) runs banana-ui headless at both panel sizes: the rows,
and the panel through the fork's test verbs: `gbpanel <screen> <capture folder> [rom]` (the companion for the
capture's game, with a stand-in for the ROM's tables, every species, move and item named by its number, or the ROM
given read and checked), `gbfeed <capture folder>` (the reader's requests answered from a capture), `gbhost` (the
wait for the ROM's data, as upstream's `gbahost`, which needs a GBA companion) and `gbtypes <species> <type> [<type>]`
(the stand-ins made after it give that species those types, the data files' names: the fork's own types' chips). It
checks Crystal's capture read into
the pages, a wild battle's start and end, the corner and Back to the menu and back and F to the menu (upstream's
`gbutton`), the rules put back when the host goes, a ROM with Crystal's title and another SHA-1 shown "Not supported"
and never asked, and upstream's `gamepanel` after it opening no Game Boy panel, where Back does nothing.

## Reading the game's memory

`ui/src/kiwami/gbpk/reader.cpp` asks the emulator for the game's WRAM as upstream's GBA companion does: a set of
`READ_CORE_MEMORY` lines every 250 ms, the next only once the last was answered, asked again after 10 s without an
answer, sent on RetroArch's stdin or through BananaFront's shared memory. The data file's addresses are read in one
set, neighbours merged into one read: Gen II is 10 or 11 reads, about 1.3 KB; Gen I 8 reads, about 1.2 KB. A set
whose replies are all there makes a snapshot; an emulator that answers with no data (`-1 no memory map defined`) is
reported, and nothing is shown. With RetroAchievements' Hardcore mode on, which sends the game to RetroArch,
RetroArch still answers the reads: the pages work (the plan's manual test M9, on the RG DS Plus, 2026-11-13).

The snapshot becomes upstream's `nds::Live`, in the DS companion's conventions, so upstream's session, logic and pages
take it. Gold, Silver and Crystal (pret's `macros/ram.asm`: `party_struct` 48 bytes, `battle_struct` 32):

- species are national numbers already; an egg is the species list's EGG (0xFD);
- items are their Gen IV numbers where upstream's logic knows them by number (the data file's `items`: the balls, the Apricorn
  balls, the type-boosting items, Light Ball, Thick Club, the rods, the stones, the trade items), checked against
  pret's ids for Gold, Silver and Crystal; any other item is 1000 + its Gen II id. The Bug-Catching Contest's Park Ball
  (x1.5) is Gen IV's Sport Ball. TM01-50 and HM01-07 are Gen IV's 328-377 and 420-426;
- the DVs go in the IVs' places (HP's from the others' lowest bits, Special as both special stats), the stat
  experience in `statExp` (a hook in `nds::Mon`: HP, Attack, Defense, Speed, Special), and the EVs stay 0;
- the gender is the DVs' (pret's `GetGender`: female while Attack << 4 | Speed is at most the species' ratio), and
  the shininess too (`CheckShininess`: Defense, Speed and Special 10, Attack's bit 1 set), through a `pid` made of the
  DVs and the OT's id and an `otSecret` that make upstream's `Mon::shiny()` give the DVs' answer;
- a battle (`wBattleMode` 1 wild, 2 trainer) has our battler from the battle's copy over the party member out, the
  foe's from `wEnemyMon` (over the trainer's party member out), the battle's own types and stat levels (7 none), and
  a trainer's whole party and class << 8 | number;
- the place is the map's group << 8 | number, with the coordinates; the time of day, the badges (Johto's, then
  Kanto's), the Pokédex, the bag's four pockets (none until every list is well formed, as PokeDaisy reads it), the
  money, the play time, the day-care and the roamers;
- the guide's flags (`Live::flags`, a guide's `done_when: flag:N`): the data file's flag banks, each laid in from its
  first bit (Crystal's event flags, 256 bytes from bit 0, so a flag's number is pret's; Red's, Blue's and Yellow's
  320 bytes of event flags from bit 0, then the toggleable objects' 32 from bit 2560), then the derived bits worked
  out from them (*The data files*). A bank not answered whole gives no flags, and no milestone is marked done by it.

Red, Blue and Yellow (pokered's and pokeyellow's `party_struct` 44 bytes, `battle_struct` 29), the same way where the
games agree, and otherwise:

- a species is the game's internal index, turned into its national number by the ROM's table
  (`GbRomData::national`, read with the ROM's tables); an index the table has no species for leaves the party unread,
  and without a ROM read (the headless tests' stand-in) the index is kept as it is;
- the stats are Attack, Defense, Speed and Special, Special in both special stats' places, as the DVs are; no held
  items, no gender, never shiny; no friendship, but Yellow's starter Pikachu has the game's happiness
  (`wPikachuHappiness`), told as the game tells it (`IsThisPartyMonStarterPikachu`: the starter's species, the
  player's OT id, and the OT name's first five letters the player's);
- the bag is one list, split into the pages' pockets by the data file: its `balls` (the Safari Ball, a key item to the
  game, among them), TM01-50 and HM01-05 as Gen IV's 328-377 and 420-424, its `key_items` (pret's
  `KeyItemFlags`), and the rest; the stones and rods by their Gen IV numbers, any other item 1000 + its Gen I id;
- a battle is `wIsInBattle` 1 wild, 2 trainer, our battler over the party member `wPlayerMonNumber` names, the
  foe's over the trainer's party member out (`wEnemyMonPartyPos`), the stat mods (7 none) with Special's for both
  special stats, and the trainer as `wTrainerClass` << 8 | `wTrainerNo`;
- the place is the map's number (`wCurMap`), the money three BCD bytes, the badges one byte, the Pokédex 19 bytes a
  bit set, and no time of day (`ANY`);
- PureRGB's switches, for its rules (*The battle rules*): the 3 bytes of species given back their original types
  (`wPkmnTypeRemapFlags`), its options byte (`wOptions3`, the matchups in bits 0-3), and the byte of event flags that
  holds `FLAG_SIGNATURE_MOVES_TURNED_OFF` (`signaturesOff`, its number).

The snapshot counts as the game's only once the party has a count of 1-6 whose species list matches the structures:
before a save is loaded WRAM holds leftovers.

### The test captures

`kiwami/tests/gbpk/fixtures/` holds PokeDaisy's RAM captures of the six games and the ROM hacks (49 folders: 17 of
Gold, Silver and Crystal, 16 of Red, Blue and Yellow, its English ones, 4 of Crystal Legacy, 4 of Yellow Legacy, 6 of
PureRed and 2 of PureBlue, all v2.7.6, whose README names the release: the tests' stand-in takes that release's
addresses, `captureRelease`;
unchanged from its `app/src/test/resources/fixtures/` at
`135ac809`, with their `README.txt`s), under its GPL-3.0 (the folder's `LICENSE` and `NOTICE`).
`kiwami/tests/gbpk-units.cpp` answers the reader's requests from them as the cores' memory maps would (C000-CFFF bank
0, D000-DFFF bank 1, banks 2-7 from 0x10000; a Game Boy game's capture is C000-DFFF alone) and checks what each README
says: CHRIS's CHIKORITA with a BERRY on Route 29 at (46, 11) in all three Crystals, the wild battles, Gold's party,
bag, money and ID, the CHAMPION's six in `gold_trainer`; Nelson's six Lv100s with their nicknames in Vermilion City's
Pokémon Center in Red, Blue and Yellow, his money, badges, play time, Pokédex and 17 bag items, Yellow's Pikachu's
happiness (and none for one with another OT), the wild CHARMANDER Lv12 against Joseph's PIKACHU, the fainted
PIKACHU; Crystal Legacy's CHRIS, with Crystal's save, read at its own addresses, and its wild HOOTHOOT; Yellow
Legacy's Nelson, with Yellow's save, read at its own addresses, and the wild CHARMANDER against Joseph. No Gen I
capture is of a trainer battle, so one is made from `red_battle` (a copy of the party's second as
the trainer's one Pokémon). The internal indexes of the captures' seven species are given as the ROM's table would
give them (pret's `constants/pokemon_constants.asm`).

## The battle rules

Upstream's logic works out the Battle page's advice (each move's damage, who moves first, each ball's catch chance)
for Generations III to V. For Gen I and II, four hook lines in `ui/src/nds/logic.cpp` and `model.cpp` hand it to
`ui/src/kiwami/gbpk/rules.h`, which follows the games' own code in pret's disassemblies (named at each rule there):

- **The type chart** is the game's own, read from its ROM with the other tables (`TypeEffects` in Gen I,
  `TypeMatchups` in Gen II, at the data file's `rom.typeChart`; `rom.cpp` `readTypeChart`). Its attacker, defender and
  multiplier triples go through the data file's `types` into a cell for each pair (a pair it doesn't list is neutral;
  Gen II's pairs after its `-2`, which Foresight takes away, count as the others), and the host hands them to the rules
  (`GameRules`, `useGameRules`) once the ROM is read, for upstream's `effectiveness()` through the chart hook in
  `model.cpp`. A pair that isn't two of the game's types and one of the four multipliers, or a chart where Water isn't
  super effective on Fire, stops the read. The retail games' give exactly what the companion had in its code before:
  Gen II's is upstream's table without Fairy, and Gen I's differs from it in five ways (pokered's
  `data/types/type_matchups.asm` against pokecrystal's): no Steel or Dark (neutral both ways), Ghost does nothing to
  Psychic, Bug and Poison are super effective on each other, Ice is neutral on Fire. The ROM tests compare the two
  cell for cell. Those five differences are still in `rules.h`, for the tests' stand-in, which has no ROM. The Team
  page's coverage still counts 17 types in Gen I, so its score there tops out 2 below the others' (accepted in the
  plan).
- **Damage**: physical or special by the move's category, which the ROM reader gives by its type and the game's split
  (the data file's `special`: the retail games' Fire and after; Gen I's one Special stat is both special stats); the
  battle copy's Attack and Defense, which already hold the stat stages, the badges' stat boosts, burn's halved Attack
  and paralysis's quartered Speed, so none of them is applied again; Gen II's Thick Club and Light Ball; both
  stats / 4 above 255; `((2 * level / 5 + 2) * power * Attack / Defense) / 50`; Gen II's type items + 10 % (Dragon Scale is
  Dragon's, Dragon Fang does nothing, the Pink and Polkadot Bows are Normal's); at most 997, + 2; Gen II's badge type
  boost, + 1/8 for the player's moves of a badge's type (the badges come from the game through the host); STAB + 1/2;
  the type matchups; the random factor 217-255 / 255. Not counted, as upstream doesn't for the DS games: critical
  hits, Reflect and Light Screen, weather, Explosion's halved Defense.
- **Speed**: the battle copy's, which holds the stages and paralysis already.
- **Catching**, with the games' bugs: Gen I's two random numbers (worked out as the probability), and Gen II's rate
  where only sleep and freeze add (10), the HP part is reckoned in bytes (a Pokémon above 341 HP looks easier to
  catch than it is, as in the game), the Level Ball skips the HP part, the Moon Ball never boosts, the Love Ball wants
  the same gender, the Fast Ball counts only Magnemite, Grimer and Tangela, and the Heavy Ball goes by the Pokédex
  weight. Master Ball: certain.
- **Hidden Power** (Gen II) from the DVs, and a stat from its base, DV, stat experience and level (`statFrom`), for the
  guide built from the ROM.
- **The fork's own types**: PureRGB's six, which no game upstream reads has (its `constants/type_constants.asm`):
  Typeless (Struggle's), Crystal (Hardened Onix's), Bonemerang (the move's: Ground that hits Flying), Tri (Tri
  Attack's), Floating (the Floating forms') and Magma (Volcanic Magmar's). They are values of upstream's `nds::Type`
  from 32 (`gbpk.h`: `TYPELESS` .. `MAGMA`), past its 18, as `GEN_I` is a value of its `nds::Gen`, and the data files
  name them `typeless` .. `magma`. The chart has cells for them (its index: upstream's 18, then these six), so their
  matchups are the ROM's, through the same chart hook, which comes before upstream's own guard on types past
  `NUM_TYPES`. Upstream's pages and advice stop at `NUM_TYPES` everywhere else (no name, grey, not counted in the
  coverage), so three more hook lines name and colour them: `ui/src/nds/pages.cpp` includes `gbpk.h`, and `typeChip`'s
  first line draws their chips (Typeless 0x68a090, Crystal 0x88d0e0, Bonemerang as Ground, the name PureRGB's
  `TypeNames` gives it, in Ground's colour, Tri 0xc8b0e8, Floating 0x98a8f0, Magma 0xd05038); `ui/src/nds/logic.cpp`'s
  `typeName` names them in the advice ("Tri moves can't touch ..."), where upstream's says "?". The Battle page's
  matchup rows list the attacking types upstream counts, so a Pokémon's weakness to one of these isn't among them.
- **PureRGB's**, read from its ROM with the other tables into the same `GameRules`, and switched by its save, which
  the host reads with each set (*Reading the game's memory*):
  - **its four matchup options** (`wOptions3`'s bits 0-3, `engine/battle/core.asm` `RemapTypeMatchupBasedOnOptions`)
    over its chart's cells: Ghost on Psychic 0x (else its 2x), Ice on Fire 0.5x (1x), Bug on Poison 0.5x (2x), Poison
    on Bug 1x (2x). Its table lists the four pairs, as the game's rule needs; the rules lay the options over them from
    the next set on;
  - **the species given back their original types** at the type NPC (`wPkmnTypeRemapFlags`, a bit each of the 23 of
    `OriginalTypings`, read from the ROM in its order): the host starts its Session again on a copy of the ROM's data
    with those species' types (`rom.h` `withOriginalTypes`), so the pages and the advice take them, and logs
    `gb companion: PureRGB: <n> species with their original types, matchups 0x<bits>` at the first set and at each
    change. A form is never switched (the game compares the internal index; none of the 23 has one). The Battle page's
    battlers have the game's own types already (it switches the battle's copy);
  - **its signature moves** (`engine/battle/remap_move_data.asm` `RemappableMoves`, read from the ROM): Drill Peck at
    110 by Fearow, Fire Punch at 105 by Magmar, and 17 more, take that power in the damage when their species uses
    them, unless the save turned them off (the event flag `FLAG_SIGNATURE_MOVES_TURNED_OFF`). The species goes by its
    national number, so Volcanic Magmar is Magmar, as the game counts it, and no other form can use its base's (the
    only one whose base has a signature, Spirit Irradiated, a Hitmonchan, knows none of them). The move is found by
    its name in the ROM, which the ROM tests check is one move's only (upstream's `damage()` gets the move's data, not
    its id). The three that change only the accuracy (Hypnosis, Fire Blast, Blizzard) change nothing here: upstream's
    logic takes no accuracy;
  - **Ghost by the attacker's base stats** (`split_stats`, `engine/battle/core.asm` `DynamicTypeCheckPlayer`): special
    when the species' base Special is above its Attack (`statsSpecial`, read from the base data), else physical;
  - **its balls** (`engine/items/item_effects.asm` `ItemUseBall`): the Hyper Ball catches outright a species whose
    catch rate is above 25, or one below a third of its HP, else it is thrown as Ultra's first number (0-150) with
    Great's factor (8); the Safari Ball's factor is 8 too (retail's 12).

`kiwami/tests/gbpk-units.cpp` checks each rule through upstream's own entry points (`effectiveness`, `damage`,
`effectiveSpeed`, `catchChance`), with the expected values worked by hand from pret's code in its comments.

## Reading the ROM

What the pages show of the games themselves (names, base stats, moves, items, learnsets, evolutions, the Pokédex,
wild Pokémon, trainers, place names) is read from the player's own ROM when the game starts, by
`ui/src/kiwami/gbpk/rom.cpp` and, for Red, Blue and Yellow, `rom1.cpp` (*Red, Blue and Yellow's tables* below), for
Gold, Silver and Crystal, `rom2.cpp`, into upstream's `nds::RomData` in the DS companion's conventions, as upstream's `ui/src/gba/gen3rom.cpp` does for the GBA games. It takes under a millisecond
on a PC. Where each table is comes from the data file's `rom` section; its layout is pret's, named where it is read.

- **Each table is checked as it is read**: every base data record names its own species and the first is Bulbasaur's,
  every move record its own move and the first is Pound's, the lists end where pret's do, the map groups' headers are
  whole, and a pointer that leaves its bank stops the read. A ROM that fails gives no tables and says which.
- **Species**: name, types, base stats (Gen II's Sp. Atk and Sp. Def their own), catch rate, base experience, gender
  ratio, growth (the same ids as upstream's later games), base friendship (70, the games' `BASE_HAPPINESS`), the TMs
  and HMs it learns (HM01-07 as 93-99), the evolutions (in upstream's `nds::evo` numbering with upstream's words:
  level, stone, trade with or without an item, friendship any time, by day or at night, Attack against Defense), the
  moves learned by level, and the Pokédex entry: category, height (feet and inches to 0.1 m) and weight (0.1 lb to
  0.1 kg the way the game reckons it for the Heavy Ball, the pounds halved less a 16th and a 32nd of that: 0.453 a
  pound where the true factor is 0.4536, so the pages show what the game works with), and both pages of text.
- **Moves**: name, type, power, accuracy and effect chance (the games' 0-255 as a percent), PP, the description, the
  category by the type (Normal to Steel physical, Fire to Dark special), and the priority from the game's own table
  (`MoveEffectPriorities`: Protect, Detect and Endure +2, Quick Attack, Mach Punch and ExtremeSpeed +1, Roar,
  Whirlwind, Counter and Mirror Coat -1) and Vital Throw's -1, kept as upstream does (signed, 0 the normal).
- **Items** below TM01: name, price, pocket and description, at the Gen IV id the data file gives or 1000 + the Gen II
  id; the TMs and HMs as Gen IV numbers them (TM01 328, HM01 420), each teaching the move `TMHMMoves` names.
- **Places**: each map of each group (`MapGroupPointers`; the last group ends where the first map's attributes start)
  by map group << 8 | number, named by its landmark, with its wild Pokémon:
  - grass by morning, day and night, each slot with its chance from the game's `GrassMonProbTable`;
  - water, whose level the game raises by 0-4 at random (`ChooseWildEncounter`), so a slot spans five levels;
  - the old, good and super rods by the map's fishing group, each entry's chance from the table's cumulative bytes as
    the game rolls them, and the time-dependent ones as their day species by morning and day and their night species
    at night. The games give every map with no water the first group (Shore), so a Shore map fishes only when it has
    water to surf: Crystal's 388 maps have 117 with wild Pokémon, none of them a building, a tower or a gate;
  - Headbutt's common and rare trees, and Rock Smash, from `TreeMonMaps` and `RockMonMaps`.
  The swarms (Dunsparce, Yanma, Qwilfish, Remoraid), which replace a map's tables while a swarm is on, aren't listed.
- **Trainers** by class << 8 | number, the key the battle's trainer has in memory: the class's name, the trainer's,
  and the team with its items and moves where the party has them, else the four moves the game gives (the last four
  learned by the Pokémon's level).
- **Hidden items**: each map's background events of the item kind (`BGEVENT_ITEM`), from the events its attributes
  point to (`data/maps/attributes.asm`; the warps, coord events and bg events in `macros/scripts/maps.asm`'s layout),
  each with the map, its x and y, and the item and event flag of its `hiddenitem`. Crystal has 85 (the National
  Park's Full Heal twice: the park's map and its Bug Contest copy share it), all PokeDaisy's by flag and item; Gold
  and Silver 87 each, pret's count. The Here page lists them (*The guides*).

Names are written as the pages write them ("CHIKORITA" to "Chikorita", "HP UP" to "HP Up", "NEW BARK TOWN" to "New
Bark Town"); the descriptions and the Pokédex's text as the games write them, their line breaks as spaces.

### Red, Blue and Yellow's tables

`rom1.cpp`, from pokered's and pokeyellow's layouts, the same way where the games are alike; it takes under half a
millisecond on a PC.

- **The species' internal order** (`PokedexOrder`), each of the 151 at one internal index, checked, is kept in the
  tables (`GbRomData::national`) for the memory reader, which reads the party's species by it.
- **Species**, by national number: as Gen II's, but for Special as both special stats, no gender (the pages draw no
  sign) and no friendship; the four moves `BaseStats` gives it as learned at level 1, before those learned by level;
  the evolutions by level, stone and trade (an entry of another kind ends them, and the moves start after the
  record's first 0, as the game reads them: Yellow Legacy's Metapod has a stray `db 7, HARDEN` among its evolutions,
  which never evolves it and leaves Harden at 7 its move); Mew's base data apart in Red and Blue (`MewBaseStats`); the
  Pokédex entry's
  height and weight (feet and inches, 0.1 lb) to 0.1 m and 0.1 kg, its text through its `text_far` to `<DEXEND>`, its
  full stop.
- **Moves**: as Gen II's, but with no effect chance or description (the games have none), and Quick Attack's +1 and
  Counter's -1 by their ids, as `MainInBattleLoop` gives them.
- **Items** up to the elevators' floors: name and price (`ItemPrices`, three bytes of decimal), at the Gen IV id
  the data file gives or 1000 + the Gen I id, in the pocket the pages give it; the TMs and HMs as Gen IV numbers them.
- **Places**: every map by its number, named as the town map names it (`LoadTownMapEntry`: an outdoor map its own
  `ExternalMapEntries` entry, an indoor one its group's in `InternalMapEntries`), with its grass and water at the
  chances of `WildMonEncounterSlotChances`, and fishing: the Old Rod's Magikarp Lv 5 (in `ItemUseOldRod`'s code, read
  when its bytes are the call, jump and load the game has; or, where the data file gives `oldRodMons`, Yellow
  Legacy's table of two at even chances, laid out as `GoodRodMons`), the Good Rod's Goldeen and Poliwag at even chances
  (`GoodRodMons`), and the Super Rod's by the map (Red's and Blue's `SuperRodData` groups at even chances, Yellow's
  `SuperRodFishingSlots` at 40, 30, 20 and 10 %). The Old and Good Rods fish any water, so they are listed where the
  Super Rod is or the map has water. A chance is the one when something bites.
- **Trainers** by class << 8 | number, named by the class (the games' trainers have no names of their own: Brock is
  his class), each class's parties up to the next class's (the last up to `TrainerAI`): a level for the party or one
  each, the moves the game gives at that level (the level 1 moves, then the last learned), and the moves some bosses
  get over them (`ReadTrainer`): in Red and Blue a gym leader's `LoneMoves` entry by the gym's number (Brock's Onix's
  Bide, Giovanni's Rhydon's Fissure in his gym) and each Elite Four member's `TeamMoves` (the fifth Pokémon's third
  move), on a party with a level each; in Yellow its `SpecialTrainerMoves`, on any party. The Champion's, which the
  code gives by his starter, aren't read: his team shows the moves of its level.
- **PureRGB's** layouts, by their keys: *The ROM hacks*.
- **Hidden items**: the maps with hidden events (`HiddenEventMaps`: Red's and Blue's a map id each, its events at
  `HiddenEventPointers`' pointer in the same place; Yellow's a map id and its pointer), each map's events (y, x, the
  function's argument, its bank and address), and of those the ones that call `HiddenItems`: the argument is the item,
  and the flag the game sets once it's found is the place of the map, y and x in `HiddenItemCoords`, as
  `FindHiddenItemOrCoinsIndex` finds it (a hidden item that isn't there refuses the ROM). Red and Blue have 54, Yellow
  55: PokeDaisy's 53 and 54 by map, flag and item, and one on `UNUSED_MAP_6F`, a map the game never loads, which
  PokeDaisy's generator leaves out and the Here page, listing the player's own map's, never shows.

### The pictures and the maps

`ui/src/kiwami/gbpk/pics.cpp` and `maps.cpp`, as pret's code draws them:

Gen II's, pokecrystal's and pokegold's; Gen I's, pokered's and pokeyellow's:

- **Gen II's LZ** (`home/decompress.asm`): literal, iterate, alternate, zero fill, and the three copies from what is
  already written (repeat, bit-flipped, reversed; a negative offset back from the end, or a positive one from the
  start), each in its short form or the long one, whose own command 7 copies as a repeat (the code falls through). A
  stream that runs past its bank, a copy that reaches outside what is written, or more than the game's buffer
  (`wDecompressEnemyFrontpic`, 0x800 bytes) is refused.
- **A species' front picture**, decoded when a page first draws it (upstream's pages decode on their own thread):
  `PokemonPicPointers`' bank and pointer (`UnownPicPointers`' first, letter A, for Unown), the bank fixed as
  `FixPicBank` does (Crystal: an index into `PicsBanks` less `PICS_FIX`, $36, a constant of pret's code kept in
  `pics.cpp`; Gold and Silver: a list of pairs), its 5, 6 or 7 tiles square (`BaseData`'s picture size; any other
  as 7, `PadFrontpic`) in columns, at that size, not padded: the pages crop a picture to what is drawn. Its palettes
  are the game's: white, the species' two colours from `PokemonPalettes`, black, and the shiny's two after them.
  Pixel 0 (white) is both the screen around the Pokémon and the white inside it, and upstream's pages draw their
  pixel 0 clear: the white the picture's edge reaches through white, side by side, is left clear, and the rest (inside
  the outline: eyes, highlights, Gen I's white bodies) is drawn white, a fifth colour (`PIC_INSIDE`, `pics.h`). So a
  Pokémon looks as in the game on any of the pages' backgrounds, where with all white clear Pikachu's body showed the
  box behind it. Crystal's animation frames, which follow the first in the same stream, aren't read: the pages show a
  still picture.
- **The Pokégear's Johto and Kanto maps** (`engine/pokegear/pokegear.asm`): the screen's 20 x 18 tiles
  (`JohtoMap`, `KantoMap`) over `TownMapGFX`'s 48 tiles (LZ), each tile in the palette `TownMapPals`' map gives its id,
  from Chris's Pokégear palettes (Kris's differ only in the cities' colour, and the map is read once, not by the save:
  hers show orange cities). A place's spot is the game's 16 x 16 player icon around its landmark's point
  (`Landmarks`), on the map the Pokégear picks (from `KANTO_LANDMARK` Kanto's, the Fast Ship's Johto's); a place with
  the special landmark (rooms the game puts on no map) is on none, and the Map page says the player is inside. A tap
  on the map names the landmark of that map nearest the cell's middle, a cell away at most. A map whose picture
  doesn't decode keeps its cells, which the pages draw as squares.
- **Gen I's picture compression** (`home/uncompress.asm`): the size (w, h in tiles, at most 7), then two 1-bit planes,
  each bit pairs written down a column's rows two bits at a time and runs of zeros (their length's bits counted by
  ones, plus `LengthEncodingOffsetList`'s 2^(n + 1) - 1), the first bit saying which plane comes first and the second
  plane its unpacking mode: both decoded across each row (a 1 flips the value), or the first decoded and XORed into
  the second, or both decoded and then XORed. The first plane in `sSpriteBuffer1` is each row's low bit. A stream that
  runs past its bank, or a size over 7, is refused. The decoded pictures of Red and Yellow were compared with pret's
  `gfx/pokemon/front/*.png`, all 151 pixel for pixel, when this was written.
- **A species' front picture** in Red, Blue and Yellow: its base data's pointer, in the bank `UncompressMonSprite`
  picks by its internal index ("Pics 1" below `TANGELA` + 1, "Pics 2" below `MOLTRES` + 1, "Pics 3" below
  `BEEDRILL` + 2, "Pics 4" below `STARMIE` + 1, "Pics 5" the rest; Red's and Blue's Mew, `cp MEW`, in its own), at its
  own size (the stream's first byte), not padded to 7 x 7, its white inside the outline kept as Gen II's. One palette: `MonsterPalettes`' id for the species into
  `SuperPalettes` (Red, Blue: the colours a Super Game Boy shows) or `CGBBasePalettes` (Yellow's own on a Game Boy
  Color), four colours; the shiny the same, Gen I having none. `readGen1` checks that Bulbasaur's decodes, at the size
  its base data gives.
- **Red's, Blue's and Yellow's town map** (`engine/items/town_map.asm` `LoadTownMap`): `CompressedMap`'s runs (a tile
  of `WorldMapTileGraphics`' 16 in the high nybble, its count in the low; 0 ends), which must fill the screen's
  20 x 18 cells exactly, in `PAL_TOWNMAP` of the same palettes. A place's spot is the game's 16 x 16 icon at its town
  map entry (`LoadTownMapEntry`'s x, y: `TownMapCoordsToOAMCoords` and `WriteTownMapSpriteOAM` put its top left at
  x * 8 + 12, y * 8 + 5); every named map has one. A tap names the place of `TownMapOrder` (the 47 the game's own town
  map steps through) nearest the cell's middle, a cell away at most, the first in that list of two as near: the
  unused map $0B's stray entry at the corner, and the buildings' second points (Route 4's Pokémon Center), name no
  cell. A map whose runs don't decode keeps its cells, drawn as squares.

`kiwami/tests/gbpk-units.cpp` reads a made-up 64 KB ROM with every table and checks each field read back, and that a
ROM whose first species isn't Bulbasaur, whose palettes' first entry isn't the games' or whose Bulbasaur doesn't
decode, or a data file without a table, gives none. It checks the LZ command by command against bytes worked from
pret's code, a made-up picture's pixels and palettes, Gold's bank pairs, and the made-up maps' pictures, cells and
spots. For Gen I: the compression on 1 x 1-tile streams in each mode and with either plane first (bits and bytes
worked from pret's code, written out in the test), a stream that runs out or a size of 0 or 8 refused; the town map's
runs, and runs one short, one over, of 0 or with no end refused; and a made-up Gen I ROM's pictures (Bulbasaur in
"Pics 3"'s bank, Mew in its own), palettes, town map picture, cells and spots, and its refusals (Bulbasaur's bank
wrong, Mew's missing, `TownMapOrder` empty or naming a map with no entry, a table missing; runs that don't fill the
screen leave the map undrawn). `kiwami/tests/gbpk-roms.sh` reads the player's own ROMs (*The ROMs for the tests*).

## The ROM hacks

ROM hacks of the six games read as games of their own, each with its data file (`<key>.ram.json`), its id
(`gbpk.h`), its row in the guide loader (`guide-games.inc`) and its line in `roms.sha1`. Each keeps its base game's
header title, so its file is found with the base game's by the title, and the SHA-1 picks it (*Which game a ROM is*).
Its addresses and constants come from its own source: the hacks publish only patches, so the user builds each at its
release's tag with the rgbds of its time (`kiwami/DEPENDENCIES.md`), and `pret-extract.py` reads the build's `.sym`
by `gbpk-symbols.txt`'s `build` line, which names the checkout, the build and the release's SHA-1 the ROM it built
must have (the hacks' own `roms.sha1` are pret's, left over). The header's title and code are read from the built ROM,
and `SOURCES`' `[pret]` records the checkout's commit and tag and the hash of the `.sym` and of every constants file
read. Only addresses, ids and SHA-1s are taken; the hacks publish no licence. A hack is on its base game's lines of
`gbpk-symbols.txt` where its symbol has the same name, and lines of its own where it differs, each with its source in
a comment. PokeDaisy's config for it, where it has one, is read too and must agree.

| Hack | Key | Source | rgbds | Base |
|---|---|---|---|---|
| Crystal Legacy v1.3.1 | `crystal-legacy` (106) | `cRz-Shadows/Pokemon_Crystal_Legacy` at `V1.3.1`, `make pokecrystal.gbc` | 0.5.2 | Crystal |
| Yellow Legacy v1.0.10 | `yellow-legacy` (107) | `cRz-Shadows/Pokemon_Yellow_Legacy` at `V1.0.10`, `make pokeyellow.gbc` | 0.6.1 | Yellow |
| PureRed v2.7.6, v2.7.7 | `purered` (108) | `Vortyne/pureRGB` at `v2.7.6` and at `v2.7.7`, a checkout each, `make red` | 1.0.3 | Red |
| PureBlue v2.7.6, v2.7.7 | `pureblue` (109) | the same, `make blue` | 1.0.3 | Blue |
| PureGreen v2.7.6, v2.7.7 | `puregreen` (110) | the same, `make green` | 1.0.3 | Red |
| Crystal Clear v2.5.11, v2.6.0 | `crystal-clear` (111) | no source: its eight builds ported from the player's ROMs (`gbpk-port.py`) | - | Crystal |

The sixteen releases, each its release's patch (BPS, from the hack's release page) applied to the retail ROM it
names, and where its data file's values come from: a build line of `gbpk-symbols.txt` (the user's build at the tag,
whose ROM must have the release's SHA-1) or a port line (the player's ROM, by its SHA-1):

| Release | SHA-1 | Patch on | Data from |
|---|---|---|---|
| Crystal Legacy v1.3.1 | `74a6727e4406c35bc2d4f81347a5c5fdb8970663` | Crystal (USA, Europe) (Rev 1) | build, and PokeDaisy's config |
| Yellow Legacy v1.0.10 | `2ac87de42afc70ef6016805acb3b206644417f97` | Yellow (USA, Europe) | build, and PokeDaisy's config |
| PureRed v2.7.6 | `2e94d09c1e16a57eb079404c030f26fdeeac949d` | Red (USA, Europe) | build, and PokeDaisy's config |
| PureRed v2.7.7 | `60d445d5a38364cc77e8fd1c043157e50e7df209` | Red (USA, Europe) | build |
| PureBlue v2.7.6 | `d419fe244fa17196f7df46ddab47c840e7573652` | Blue (USA, Europe) | build, and PokeDaisy's config |
| PureBlue v2.7.7 | `b96ee563112c2b17ce1828e48446e1d71d61e8b5` | Blue (USA, Europe) | build |
| PureGreen v2.7.6 | `fe4c63a67c8b28770916cc7b1788f9eeb04ccf02` | Blue (USA, Europe) | build |
| PureGreen v2.7.7 | `258ec7fef3d966cfb2a7e16c15fe1a329cf392ce` | Blue (USA, Europe) | build |
| Crystal Clear v2.5.11 | `a1c4da6b0057c98fe4ebea45d6812a484fc69abd` | Crystal (USA) | port, and PokeDaisy's config |
| Crystal Clear v2.5.11 Color Filter | `6fc677bf7a9db103cb9ee11ac08d26782e69ae41` | Crystal (USA) | port, and PokeDaisy's config |
| Crystal Clear v2.5.11 SGB Mode | `8be3dea853b39442f36f94c3988e074788c5ecec` | Crystal (USA) | port |
| Crystal Clear v2.5.11 Color Filter SGB Mode | `913c49bd487efb4516b94fc427a1b12628be3daa` | Crystal (USA) | port |
| Crystal Clear v2.6.0 | `84d5c4924c3f1f3fc690669148b7e392948fb23d` | Crystal (USA) | port, and PokeDaisy's config |
| Crystal Clear v2.6.0 Color Filter | `534876e4e4d0d79a82fef3bbe5bea11c40451727` | Crystal (USA) | port, and PokeDaisy's config |
| Crystal Clear v2.6.0 SGB Mode | `059632e84a92d6870a1e83c313a72974224f9c1c` | Crystal (USA) | port |
| Crystal Clear v2.6.0 Color Filter SGB Mode | `88c943e6d76dbde9f8edace5df396fe6bbc9e146` | Crystal (USA) | port |

PokeDaisy's config, where it has one, is read too, and a value both give must agree. The guides: Crystal Legacy's and
Yellow Legacy's PokeDaisy's, PureRGB's Red's and Blue's converted, Crystal Clear's built from its ROM (*The guides*).

**Crystal Legacy** is Crystal's engine, its WRAM mostly 11 bytes on: its bag holds 84 items (`itemsMax`, PokeDaisy's),
its TM01 is item 0xC1 (`firstTm`), its Ghost moves are special and its Dark moves physical (its damage checks them
before `SPECIAL`: `gbpk-symbols.txt`'s `split` lines). Three of its ROM tables are laid out its own way, read by
`rom2.cpp` by their keys:

- `dexEntryFar`: a species' Pokédex page is a bank and a pointer (`PokedexDataPointerTable`, `dba`), not a pointer
  into the bank of its 64;
- `trainerGroupsFar`: a trainer class's group is a bank and a pointer, and its party types have four more bits
  (`sizes`' `trainerNickname`, `trainerDvs`, `trainerStatExp`, `trainerHappiness`, from its
  `constants/trainer_data_constants.asm`), each a field before the item and the moves, which are passed over: a
  foe's preview takes the default DVs;
- `rockSmashMons`: Rock Smash's sets are a table of their own, from 0 (`RockSmashMons`).

Its guide, `crystal-legacy.json`, is PokeDaisy's, converted as Crystal's (*The guides*).

**Yellow Legacy** is Yellow's engine and structures (its header's title is Yellow's, `POKEMON YELLOW`, with no code: a
Color cart of 2 MB, MBC5). Its bag holds 59 items (`bagSlots`, its `BAG_ITEM_CAPACITY`), which took the padding after
`wGameProgressFlags`, so `wPlayerMoney` to the map and the coordinates, the badges, the player's ID, Pikachu's
happiness and the toggleable objects' flags sit 78 bytes on (and `wIsInBattle` and `wTrainerNo` one); its items are
Yellow's, its trainer classes 51 (Yellow's 47). Its Ghost moves are special (Ghost after its `DEF SPECIAL`: no `split`
line). It keeps pret's older names for some symbols, each given on a line of its own in `gbpk-symbols.txt`:
`STARTER_PIKACHU`, `GBCBasePalettes`, `wMissableObjectFlags`, `HS_CERULEAN_CAVE_GUY` and `HiddenObjectMaps`. Two of
its ROM's records are its own, read by `rom1.cpp` as the game reads them (*Red, Blue and Yellow's tables*): its Old Rod
is a table of two (`oldRodMons`, `OldRodMons`: Goldeen and Poliwag at 5), and its Metapod has a stray entry among its
evolutions. Its guide, `yellow-legacy.json`, is PokeDaisy's, converted as Yellow's (*The guides*).

**PureRed, PureBlue and PureGreen** (PureRGB) are Red's engine, three games of one source, each with its own data file
(their builds differ in over a thousand symbols), two releases each. PureRed and PureBlue keep Red's and Blue's header
titles, and PureGreen has its own (`POKEMON GREEN`, which no retail game here has); all three are Color carts. Each
version is its own checkout at its tag, so the game's `build` lines name two folders: their constants must agree
(they do), and where the two builds put a table elsewhere (its wild slots, fishing, town map and palettes) each
release has the address of its own, laid over the game's when the ROM is that release (*The data files*). PokeDaisy
reads PureRed's and PureBlue's v2.7.6 (`GEN1_PURE_RED`, `GEN1_DEX_PURE_RED`), checked against that release's values;
v2.7.7 and PureGreen are the builds' alone. Its memory is in WRAM bank 1 (it switches D000 to bank 2 for its palettes,
which the cores' memory maps don't follow); its bag holds 30 (`bagSlots`), its items are its own (its Hyper Ball where
Red's Town Map was, a ball Gen IV hasn't: 1000 + its id, in the balls' pocket), and it has six types of the fork's own
(Typeless, Crystal, Bonemerang, Tri, Floating, Magma: Tri, Floating and Magma special, Ghost by the attacker's base
Attack and Special, `split_stats`). Its text has words, signs and quotes of its own (`charset` `pure`, `text.cpp`).
Its ROM is laid out its own way where `rom1.cpp` reads these keys instead of the retail tables':

- `baseDataSize` 35 and `basePicBank`: base data of 35 bytes (Mew among them), each front picture's bank its own byte;
- `nonDexBaseData` and `nonDexSpecies`: its forms, internal species that carry a base species' Pokédex number
  (Floating Weezing and Magneton, Hardened Onix, Armored Mewtwo, Powered Haunter, the five spirits, Winter Dragonair,
  Volcanic Magmar), their base data in a table of their own, in that list's order. Each goes after the 151 in the
  species, its base's from `formsAt` as upstream lays forms out, named as its base, with its own stats, types,
  learnset and picture, and its base's Pokédex page; the reader gives a party member of a form its base's number and
  the form (`Mon::form`). Its real MissingNo., in that list with no number, fights in its Champion's Arena: it is
  left out of a team;
- `dexEntryData`, `dexCategoryMap` and `dexCategories`: the Pokédex pages, fixed records by number with a
  `text_far_end` (`textFar`, its renumbered command), their categories apart;
- `moveNameTable` and `itemNameTable`: the names, a pointer each;
- `priorityMoves`: the moves that go first, a list (`PriorityMoves`), and none last;
- `trainerMoveSets`, `loneMoveSlots` and `teamMoveSixth`: its parties' two more kinds, `$FE` (a level each, bit 7 an
  alternate palette) and `$FD` (a moveset from `MoveSetMappings`, four moves a member: the Elite Four's Lance's and
  the Champion's Arena's), its `LoneMoves` naming the move's place, and its `TeamMoves` the sixth member's second
  move;
- `goodRodList`, `goodRodOcean` and `oceanMaps`: its Good Rod's four of a list, another four on its ocean maps (its
  Old Rod, Magikarp or Goldeen in its code, is read by the code's bytes);
- `internalMapEntriesWild`: its indoor town map entries, a byte more each;
- `hiddenItems2`, `hiddenItems3`, `hiddenItems5`: its hidden items of two, three and five, functions of their own.

Its forms show their own types on the Battle page (the battle's copy) and their own stats everywhere (the memory's);
the Party and Team pages and the team advice take a Pokémon's types from its species, as upstream does for its own
GBA hacks' forms, so there a form shows its base's. Its switched types and matchups, its signature moves, its Ghost
and its balls: *The battle rules*. Its guides: *The guides*.

**Crystal Clear** (ShockSlayer's open-world hack of Crystal) publishes no source, so its values are found in the
player's ROMs (*Where the data comes from*): its eight builds, v2.5.11 and v2.6.0 each in Standard Colors and Color
Filter, each with and without SGB Mode, all with Crystal's header (`PM_CRYSTAL`, `BYTE`). PokeDaisy's configs
(`GEN2_CRYSTAL_CLEAR_V2_6_0` and `_V2_5_11`, its Pokédex's and art's) cover the four that aren't SGB Mode and agree
with the port. Its RAM is Crystal's but for the map ids (DA3A), the caught flags (DA0E) and its event flags from
2048 on, kept in a second block (`eventFlags2`, D6F6, the 40 bytes Crystal leaves after `wCmdQueue`); its species,
moves, types and chart are Crystal's, its items Crystal's by their names. The two versions differ in the move
descriptions' and the evolutions' pointers, each release's own. Its ROM is read with these of its own:

- `textDict`, `textDictFirst`: its text is packed. `PlaceNextChar` looks each byte from 0x16 to 0x5F up in a table of
  three bytes: a word in bank 0, expanded in place (itself packed: "POKéMON" is "#MON"), or a routine; a routine for
  one of the character set's breaks, or a name in WRAM (`<PLAYER>`), decodes as the character set has it, and any
  other stops the text there, logged once (`gb companion: text: unknown routine for 0x..`). Every move description
  and Pokédex page decodes as Crystal's (two categories the hack shortened, "LITTLEBIRD" and "LITTLEBEAR");
- `landmarkRegions`, `landmarkRegionsFirst`: its 21 landmarks past the Fast Ship (Viridian Forest, Cherrygrove Bay,
  ...) are each on the Pokégear map of a stand-in landmark its table names (its `RegionCheck`); the last, Origin
  Plains, reads the code after the table, and is on no map;
- `fishGroupSize` 6 and `fishChances` 100: a fishing group is its three rods' pointers (no bite chance), and a rod's
  chances are out of 100;
- `treeMonsFirst` 1: `TreeMons` begins at set 1 (Crystal's has a set 0);
- `trainerGroupsFar` (Crystal Legacy's) and `trainerTeams`, `trainerItem`, `trainerNickname`, `trainerMoves`: its
  `ReadTrainerParty` is its own. A trainer whose type is `trainerTeams` has a party for each badge count, 0 to 15, each
  with a type of its own (386 of its 538); a member's item, nickname and moves come in that order. Its trainers are
  found by counting the `-1`s before them, so a record with no name (class 39's eleventh) is passed over, its number
  kept. The ROM's data gives each trainer its first party; the host gives the pages the parties for the save's badges
  (Johto's and Kanto's counted, 15 at most), a copy of the ROM's data made when that count changes, which starts the
  Session again (`gb companion: the trainers' parties for N badges`);
- `monPalettes`: its own palettes, which a new game shows (an option's bit, D9C4 bit 2, picks Crystal's colours
  instead; PokeDaisy took those). The Color Filter builds' are all filtered: the reader checks the first entry's two
  colours are the same, not Crystal's own;
- `leader<Name>`, `elite<Name>`, `champion` (its guide's classes, *The guides*): its trainer classes are renumbered
  (Crystal's first rival's class is gone, so Will's is 10 and Brock's 16, Crystal's 11 and 17), and found by their
  names and their first trainers' (`port.trainer`). It has classes past Crystal's with the same trainers' names
  (post-game Elite Four and Champion classes of names of their own, a Champion class and an Elite 4 class of other
  trainers), which that leaves out. Its badges' bits are Crystal's (`port.same`): it keeps Crystal's `EngineFlags`
  whole (`engineFlags`, found by its bytes), the table `setflag ENGINE_<badge>` goes through.

Its guide is built from its ROM: *The guides*.

### Adding a version

A release no data file lists is "Not supported" (*Which game a ROM is*) until it is added. Its rules and layouts may
have changed with it, so adding it is a step of its own, tested as the others were:

1. **The ROM**: the release's patch applied to the retail ROM its page names, in `GB_ROMS`' `romhacks/`; its SHA-1 is
   the release's.
2. **Its values**, for a hack with a source (Crystal Legacy, Yellow Legacy, PureRGB): a checkout at the release's tag
   beside pret's (a checkout a version, as PureRGB's two: `git clone ... <hack>-<version>`, `git checkout <tag>`),
   built with the rgbds it was released with (its `rgbdscheck.asm` names the oldest it takes; PokeDaisy's capture
   README, where it has one, names the one it built with): `make clean`, then `make RGBDS=<rgbds folder>/ <build>`.
   The build's `.gbc` must have the release's SHA-1, or the rgbds or the tag is wrong. A `build` line in
   `kiwami/tools/gbpk-symbols.txt` beside the game's others, with the folder, the build, the SHA-1 and the version.
   For Crystal Clear (no source): a `port` line for each of the version's builds, by its SHA-1.
3. **The scripts**, in order: `pret-extract.py`, `gbpk-port.py` (Crystal Clear), `pokedaisy-extract.py`
   (*Running the extraction again*). A symbol the new build hasn't, a constant its builds disagree on, or a value the
   port can't find stops the run and names it: a line of its own (a renamed symbol, another port method), with its
   source in a comment, or code where the layout changed (a reader's key, as the hacks' own layouts are). Where the
   versions' addresses differ, each release gets its own in the data file. Read the diff of `gbpk-extra.json`,
   `gbpk-port.json` and the data files.
4. **PokeDaisy**: if its pinned commit reads the version (`GameTitles.kt`'s SHA-1, a config), the script checks it
   against the build's values (`PD_RELEASES` names the release it reads where it reads one of several; `PORTED`
   Crystal Clear's versions). Its captures of the version, if it has any, go into `kiwami/tests/gbpk/fixtures/` as
   they are, named in that folder's `NOTICE`, with `gbpk-units.cpp`'s checks of what their READMEs say.
5. **The lists**: the release's line in `kiwami/tests/gbpk/roms.sha1` (the file's own name), its row in the table
   above, and in `kiwami/DEPENDENCIES.md` the hack's tag, commit and date (and a row for an rgbds version not there
   yet).
6. **The tests**: `kiwami/tests/ci.sh`, then `kiwami/tests/gbpk-roms.sh <pokedaisy checkout>` with the ROM in
   `GB_ROMS`. Its checks of a hack's own values (Falkner's levels, PureRGB's forms and signature moves, Crystal Clear's
   road) and of each guide's bosses against the ROM's teams show what the version changed: a guide converted from
   PokeDaisy's (Crystal Legacy's, Yellow Legacy's) has the teams of the version PokeDaisy generated it from, and a
   change there is PokeDaisy's to take in first. Then the game on the device, as the plan's manual tests did.

## The data files

`/usr/share/banana/companions/gb-pokemon/<game>.ram.json` (`red`, `blue`, `yellow`, `gold`, `silver`, `crystal`, and the
ROM hacks': `crystal-legacy`, `yellow-legacy`, `purered`, `pureblue`, `puregreen`, `crystal-clear`), JSON with sorted keys:

```json
{ "schema": 1, "kind": "gb-pokemon-ram", "game": "crystal", "gen": 2, "title": "Crystal",
  "header_title": "PM_CRYSTAL",
  "releases": [ { "sha1": "f2f52230...", "name": "USA, Europe (Rev 1)", "code": "BYTE" } ],
  "ram": { "partyCount": { "bank": 1, "addr": "0xDCD7", "src": "pokedaisy pret (wPartyCount)" } },
  "sizes": { "itemsMax": 20, "ballsMax": 12, "keyItemsMax": 25, "speciesCount": 251, "eventFlagBytes": 256,
             "numPokemon": 251, "numMoves": 251, "firstTm": 191 },
  "flags": [ { "ram": "eventFlags", "bytes": 256, "first": 0 } ],
  "derived": [ { "bit": 2048, "any": [ 68, 1464 ], "for": "e4-will" } ],
  "rom": { "baseData": { "bank": 20, "addr": "0x5424", "src": "pokedaisy pret (BaseData)" } },
  "items": [ [ 1, 1 ], [ 2, 2 ], [ 4, 3 ], [ 5, 4 ], [ 8, 81 ] ], "balls": [ 1, 2, 4, 5, 157 ],
  "types": { "0": "normal", "7": "bug", "20": "fire", "27": "dark" }, "special": [ 20, 21, 22, 23, 24, 25, 26, 27 ] }
```

- `header_title` is the ROM header's title (0x134), the same for a game's releases; `code` is a release's game code
  (0x13F), which only the Game Boy Color games have (Crystal's Australian release has its own, `BYTU`). A release
  with `"hack": true` is a ROM hack read as the game (Fast Red and Fast Blue): `gbpk-symbols.txt`'s `hack` lines,
  each checked to be a patch of one of the game's releases in `kiwami/tests/gbpk/roms.patches`. A release may have
  `ram` and `rom` of its own, where a ROM hack's versions disagree (each rebuilt: PureRGB's): every release has them,
  the game's sections don't, and the one the ROM is lays them over the game's (`games.cpp` `pickRelease`; a file
  otherwise is refused).
- Gen I's `ram` keys are PokeDaisy's `Gen1Config` names where it reads them (`bagCount`, `badges`, `curMap`,
  `isInBattle`, `playTime`, ...); the Game Boy has no WRAM banks, so pret's symbols give D000-DFFF bank 0 and the file
  says bank 1, as the cores map it. `sizes` has `bagSlots` (PokeDaisy's and pret's `BAG_ITEM_CAPACITY`, checked
  equal) and Yellow's `starterPikachu` (its internal index). A size both sources give must agree.
- A `ram` address's `bank` is 0 for C000-CFFF and HRAM, 1 for the D000 bank the cores map there, and from 2 up
  another WRAM bank, read at `0x10000 + (bank - 2) * 0x1000 + (addr - 0xD000)` through `READ_CORE_MEMORY`.
- `sizes` are counts and ids: the pockets' capacities, the species, the bytes of event flags (pret's `NUM_EVENTS` /
  8), the species, moves, trainer classes and landmarks (pret's constants), Vital Throw's move id, Kanto's first
  landmark and the Fast Ship's (`kantoLandmark`, `fastShipLandmark`: which Pokégear map a place is on), and TM01's
  item id (PokeDaisy's `firstTm`). Gen I's: the species and their internal indexes, the moves, the items, the trainer
  classes and the maps (`numPokemonIndexes`, `numMaps`, ...), the first indoor map, the first TM and HM items
  (`tm01`, `hm01`: the five HMs after the items, the fifty TMs right after them), Quick Attack's and Counter's ids, and in Red and Blue each gym
  leader's class (`leaderBrock` .. `leaderGiovanni`), by pret's constants.
- `rom` keys are a table's start; Gen I's are Gen II's names where the table plays the same part (`baseData`,
  `pokemonNames`, `moves`, `trainerGroups`, ...), and their own for the rest (`dexOrder`, `wildData`, `oldRod`,
  `trainerGroupsEnd`, ...), each with pret's symbol in `src`.
- `rom` is where each ROM table is: its bank and its address in the bank's window (bank 0 at 0000-3FFF, the others at
  4000-7FFF), from pret's symbols, and where PokeDaisy's `Gen2Dex.kt` gives the same table, checked equal to its
  value (`src` says which), and `Gen2Art.kt` the Pokégear's map tables (its `townMaps` are `johtoMap` and
  `kantoMap`); Gen I's palettes from `Gen1Dex.kt` (`monsterPalettes` as `monPaletteIds`, `cgbPalettes` as
  `palettes`) and the town map's from `Gen1Art.kt`. Gen I's pictures' banks are `pics1` .. `pics5` (each section's
  first picture; only the bank is used), Red's and Blue's `mewPicFront`, and the internal indexes they start after,
  `picsTangela` .. `picsStarmie` in `sizes` (pret's constants; PokeDaisy's `picsBank`, `picsBankBreaks` and
  `mewPicsBank` checked against them). Crystal looks a Pokédex entry's bank up in a table (`dexEntryBanks`); Gold and Silver count it from the
  first entry's (`dexEntryFirst`, checked against PokeDaisy's `dexEntryFirstBank`). Crystal fixes a picture's bank by
  `picsBanks`, Gold and Silver by `picBankFixes`. A ROM hack's own layouts have keys of their own, which `rom2.cpp`
  reads instead of the retail tables' (*The ROM hacks*): `dexEntryFar`, `trainerGroupsFar`, `rockSmashMons`, and
  Crystal Clear's `textDict` and `landmarkRegions` with their `sizes` (`textDictFirst`, `landmarkRegionsFirst`,
  `fishGroupSize`, `fishChances`, `treeMonsFirst`, `trainerTeams`, `trainerItem`, `trainerNickname`,
  `trainerMoves`). A ported game's `src` says how the port found the value (`port (<symbol>: votes 12)`, `code`,
  `data 32`, ...), with `pokedaisy` where PokeDaisy has it too.
- `items`, `balls`, `key_items`, `types`, `special` and `split_stats` are the game's own ids (pret's constants, read
  by `pret-extract.py` through `gbpk-symbols.txt`'s `item`, `items`, `keyitems`, `types` and `split` lines):
  - `items` pairs an item's id with its Gen IV id, for the items upstream's logic knows by number (the balls, the
    stones, the rods, the held items its rules name); any other item is 1000 + its own id. `balls` are the balls among
    them, and Gen I's `key_items` its `KeyItemFlags`' (the bag's pockets). Only the names pret's `const` macro gives
    are items: pokecrystal's `SAFARI_BALL` is a `DEF` of Moon Stone's id, not one.
  - `types` names each type id in the fork's words (`normal` .. `dark` in `nds::Type`'s order; Gen I has no Steel or
    Dark, and Bird and Curse's `???` have none). `special` are the types whose moves are Special, from the constants'
    `SPECIAL` on, as the games split them (pret's `engine/battle/effect_commands.asm`); a game's `split` lines move a
    type in or out of it, or to `split_stats`, whose category goes by the attacker's base Attack and Special. A move's
    category is its type's (`rom.h` `category`), and `rules.h`'s damage takes Attack or Special by it.
  - The file refuses to load without `items` and `types`, or with a type name it doesn't know.
- `guide` is `"rom"` for a game whose guide the host builds from the ROM's trainers (`gsguide.cpp`: Gold and Silver),
  `"rom-regions"` for one whose guide is built so in its regions' order (Crystal Clear: *The guides*);
  the others' are their `<game>.json`. `guide_levels` is `"rom"` for a game whose guide file's bosses take the levels
  of their trainers' teams in the ROM (PureRGB's, *The guides*). `dex_size`, when given, is the Pokédex's size (else
  151 or 251). `charset`, when given, is the text's character set (`pure`, PureRGB's; else the generation's). A
  `const` line whose key has a dot (`const.flag.<NAME>`, `const.class.<NAME>`) is for the guides' conversion and
  stays out of the data file's `sizes`.
- An `item` line of `gbpk-symbols.txt` with Gen IV id 0 is a ball Gen IV hasn't (PureRGB's Hyper Ball): in `balls`
  only, and 1000 + its id. A `const` line may name several files joined by `+`, read in that order as the game
  includes them (PureRGB's base data's constants use its battle and item constants').
- `flags` are the banks of the save's flags the guide reads, each at a `ram` key's address, its `bytes` laid into
  `Live::flags` from bit `first` (a byte's first; no two over one bit). `derived` are bits worked out from those
  after each read: `bit` is set when `all` (or `any`) of the listed bits are, and `for` names the milestone that reads
  it. Crystal has its event flags and five derived bits; Red, Blue and Yellow their event flags, their toggleable
  objects' after them, and five derived bits (*The guides*); Crystal Clear its two blocks of event flags, the second
  from bit 2048. The reader asks for a bank 256 bytes at a time.

## The guides

The Guide page's milestones and notes, and the Here page's hidden items, in upstream's guide schema
(`nds-pokemon-guide`, schema 1, `docs/COMPANIONS.md`), loaded through upstream's `nds::loadGuideFile` with
`nds::guideResolver` over the ROM's data. The six games and the ROM hacks are rows of upstream's guide loader by a
hook (`ui/src/kiwami/gbpk/guide-games.inc`, included in `ui/src/nds/guide.cpp`'s `GAMES`): their ids, keys and codes
(Gold's, Silver's and Crystal's headers', a hack's its base game's; Red's, Blue's and Yellow's `PKRD`, `PKBL`, `PKYL`
are the fork's own, as their carts have none). The host (`host.cpp`) loads `<key>.json` from the data folder (PureRGB's at the ROM's levels, below), or for Gold and
Silver builds the guide from the ROM (below); no file, or one refused, logs `gb companion: no guide: <why>`, and the pages go on with the hidden
items alone. Either way it logs `gb companion: guide: <N> milestones, <M> hidden items`.

**Crystal's**, `crystal.json`, is converted by `pokedaisy-extract.py` from PokeDaisy's `GuideCrystal.kt` (the bosses,
their order and their rules, and the tips) over `GuideCrystalGen.kt` (the flags, and each boss's team, generated
there from pret/pokecrystal):

- **Milestones**, PokeDaisy's 22 bosses in its order: the eight Johto gyms, the Elite Four, Lance, the eight Kanto gyms,
  Red. Each names its trainer by class << 8 | number (`trainer_ids`: the team the Guide page shows is the ROM's) and
  its team's top level as `level_cap` and the foe's `ace_level`. A gym is done by PokeDaisy's own flag, its
  leader's `EVENT_BEAT_*` (`flag:1213` for Falkner), not its badge, so each leader is followed whatever order the
  Kanto gyms are taken in; Lance by `EVENT_BEAT_ELITE_FOUR`. The Elite Four and Red are done by rules over two flags,
  which upstream's `done_when` can't say, so each is a derived bit: an Elite Four member's is set when the League is
  won or the member's room flag is (the game clears the rooms' flags whenever the Indigo Plateau's Pokémon Center
  loads), Red's when the League is won and `EVENT_RED_IN_MT_SILVER` is (set from a new game while he's hidden, cleared
  by the Hall of Fame, set again once he's beaten), as PokeDaisy's `crLeague` and Red's lambda say.
- **Places**: a boss's place by PokeDaisy's words (a gym's without " GYM"), named as the game's landmarks are, so the
  resolver finds its maps by the ROM's landmark names; PokeDaisy's "POKéMON LEAGUE" and "MT. SILVER" are the game's
  Indigo Plateau and Silver Cave. `kiwami/tests/gbpk-roms.sh` checks every place and every boss's team (its top level)
  against each Crystal ROM.
- **No `opens`**: PokeDaisy has nothing of which places each boss opens, so the advice's catch suggestions look at the
  place the player is in and none further on.
- **Notes**: the tips page's two entries (the time of day, the Headbutt trees), in PokeDaisy's words; their hints,
  the answer's first words for PokeDaisy's quiz, are left out.
- **Hidden items** are the ROM's (*Reading the ROM*), not the file's: the host adds a secret for each, on its own map
  with its x and y, "A hidden <item>." by the ROM's item name, every one listed whether found or not, as upstream's
  companions list theirs. Gold, Silver, Red, Blue and Yellow have theirs too.

**Crystal Legacy's**, `crystal-legacy.json`, is converted the same way from `GuideCrystal.kt`'s `BOSSES_CRYSTAL_LEGACY`
(`clBoss`, `clLeague`) over `GuideCrystalLegacyGen.kt` (its flags and teams, generated there from Crystal Legacy
v1.3.1's build), with Crystal's tips. Its data file's `flags` are its event flags (`wEventFlags`, 256 bytes at its own
address) and the Elite Four's derived bits after them; its RAM constants there are checked against its build's
symbols. Where it differs from Crystal's:

- **Its own teams and flags**: the same 22 bosses in Crystal's order, each with Crystal Legacy's team (Falkner's top
  level 10, Red's 93). Red is done by its own `EVENT_DEFEATED_RED` (`flag:2001`), which Crystal Legacy sets when he's
  beaten (it clears `EVENT_RED_IN_MT_SILVER` instead, the opposite of Crystal), so his milestone needs no derived bit.
- **The gyms that follow the badges**: Chuck, Jasmine and Pryce can be taken in any order, so each gym's script picks
  its team by the badges owned (`readvar VAR_BADGES` in its `maps/*Gym.asm`: 5 badges its second team, 6 its third,
  any other count its first; PokeDaisy's `clScaledBoss`). The milestone shows the team for the badges the story's
  order has there, the gyms before it: Chuck's first (4 badges, top level 31), Jasmine's second (5, 36), Pryce's third
  (6, 38). Its `tips` say so, with the other teams' top levels, which the advice shows with the next milestone.

**Red's, Blue's and Yellow's**, `red.json`, `blue.json` and `yellow.json`, are converted by `pokedaisy-extract.py` from
PokeDaisy's `GuideGen1Gen.kt` (each game's bosses with the flags that mark them beaten, and its in-game trades,
generated there from pret/pokered and pret/pokeyellow) by the rules of `GuideGen1.kt` (a boss is beaten when any of its
flags is set; a flag id from 0x10000 is a toggleable object's, from 0x40000 a badge's), which the script checks are
what it takes them for:

- **Milestones**, PokeDaisy's 13 bosses in its order: the eight gyms, the Elite Four, the Champion. None names a
  trainer id: each foe is found in the ROM by name and its team's top level (`foe.name`, `ace_level`), Gen I's
  trainers being named by their class (Brock); a gym leader's name is PokeDaisy's ("Lt. Surge", which finds the ROM's
  "Lt.Surge", the resolver comparing letters and digits only). The Champion's three teams, one for each starter the
  rival can have (PokeDaisy picks one by `wRivalStarter`; upstream's guide shows the first), are all his milestone's:
  his class is the ROM's `Rival3`, his milestone "Champion: your rival", and the advice calls him "your rival"
  (`leader`). The places are the gyms' cities and the Indigo Plateau, named as the town map names them.
- **Done**: a gym by its badge (`badge:1` .. `badge:8`, `wObtainedBadges`' bits in the gyms' order). The Elite Four and
  the Champion by a derived bit each, set when their room's event flag is (`EVENT_BEAT_LORELEIS_ROOM_TRAINER_0`, ...,
  `EVENT_BEAT_CHAMPION_RIVAL`) or the Cerulean Cave guard is hidden (`TOGGLE_CERULEAN_CAVE_GUY`, 8 in Red and Blue, 9
  in Yellow, which the Hall of Fame hides): the Indigo Plateau's lobby clears the rooms' flags after a loss, so a
  member stays beaten only once the League is won. The data file's `flags` are the event flags (`wEventFlags`, 320
  bytes, bit 0 on) and the toggleable objects' (`wToggleableObjectFlags`, 32 bytes, from bit 2560), the derived bits
  2816-2820 after them; the cave guard's number is checked against pret's constant. The hidden items' and trades'
  flags aren't read.
- **Trades** are the Pokédex's notes (`evolutions`) on the Pokémon given, by their place in PokeDaisy's words: "From an
  in-game trade in the Route 2 Trade House." (Red's and Blue's nine, Yellow's seven). The Pokémon the trade wants
  isn't named: the file holds no species names. Upstream's pages show these notes on the Dex page and in the catch
  suggestions; they show no guide `notes`, so the trades aren't those.
- No `opens` and no tips, as PokeDaisy's Gen I guides have neither. Its item balls, gifts and key items aren't taken;
  its descriptions of Yellow's items (`ItemDescriptionsYellow.kt`) aren't either, as they name the games' items (they
  are in the reference data's `yellow/text.json`).

**Yellow Legacy's**, `yellow-legacy.json`, is converted the same way from `GuideGen1Gen.kt`'s `G1L_` tables (generated
there from Yellow Legacy v1.0.10's build) by `GuideGen1.kt`'s `YELLOW_LEGACY_GUIDE_RAM` and `YELLOW_LEGACY_WORLD`,
which the script checks are wired as Yellow's. It has Yellow's 13 bosses in Yellow's order, the code `PKYL` (its
header's, Yellow's, has none), and its own teams: Lt. Surge's top level 29, Erika's 35, Koga's 43 (Yellow's 28, 32,
50). Its flags are Yellow's: the event flags at Yellow's address, the toggleable objects' at its own (`0xD5F3`, its
`wMissableObjectFlags`), the Cerulean Cave guard its object 9, and the same derived bits 2816-2820; its data file's RAM
constants there are checked against its build's symbols. Its trades are eight, Yellow's seven and one in the Saffron
Pidgey House.

**PureRed's, PureBlue's and PureGreen's**, `purered.json`, `pureblue.json` and `puregreen.json`, are Red's and Blue's
(PureGreen's Red's), converted by the same script from the same tables (`GEN1_HACK_GUIDES`), as PokeDaisy has none of
PureRGB's. They have Red's 13 bosses in its order, with PureRGB's own values where they differ:

- **Its flags, by name**: each event flag of Red's milestones goes through its name to PureRGB's number
  (`gbpk-symbols.txt`'s `const.flag.<NAME>` lines, read in both games' `constants/event_constants.asm`; the conversion
  stops on a flag no line names, or a name PureRGB hasn't), and the Cerulean Cave guard through each game's
  `TOGGLE_CERULEAN_CAVE_GUY`: 9 in PureRGB, which put an object before it. The data file's `flags` are Red's banks at
  PureRGB's addresses (its toggleable objects the same 32 bytes, `flag_array $100` in its `ram/wram.asm`), the
  derived bits 2816-2820 after them.
- **Its bosses by trainer id**: PureRGB has a Champion's Arena with every boss's rematch teams (Lv 70-100), parties of
  the same classes after the story's, so finding a boss by name would take them too. Each milestone names its trainers
  (`trainer_ids`): its class from PureRGB's constants (the leaders' `leader<Name>`, `const.class.<NAME>` for the Elite
  Four and `RIVAL3`, two lower than Red's), its party the story's fight in the map's `object_event` (`OPP_BROCK, 1` ..
  `OPP_GIOVANNI, 3` at Viridian Gym, `OPP_LORELEI, 1` ...), the Champion's three by his script, one for each starter
  (`GEN1_BOSS_PARTIES`). The ROM tests check them both ways: in PureRGB's ROMs each is a trainer of the boss's name
  (the Champion's class has none there: `li ""`, "shortened for some free space"), and in Red's and Blue's the same
  party numbers are the ones their guides find by name and level.
- **Its levels, from the ROM**: the milestones have no `level_cap` or `ace_level`, and the data file says
  `"guide_levels": "rom"`: the host gives each the highest level of its trainers' teams in the ROM (`gsguide.cpp`
  `romLevels`), so Brock's is 14, Giovanni's 64, the Champion's 72 (Red's 14, 50 and 65).
- **No trades**: PureRGB's in-game trades are its own (`data/events/trades.asm`), so Red's notes aren't taken.

**Gold's and Silver's** come from the ROM, as PokeDaisy has no guide for them (the data file says `"guide": "rom"`):
`romGuide` (`ui/src/kiwami/gbpk/gsguide.cpp`, after upstream's `nds::guideFromRom`, which upstream since removed) makes
a milestone of each trainer class the ROM names Leader, and of the Elite Four's and the Champion's classes (the data
file's `eliteWill` .. `eliteKoga` and `champion`, from pret's constants), with every trainer of the class
(`trainer_ids`) and the lowest-levelled team's top level as `level_cap`, and its type the one most of that team has.

- **Order**: the story's stages, by level in each: Johto's leaders, the Elite Four, the Champion, then Kanto's
  leaders. Level alone would be wrong: Janine's team (top Lv 39) is below Clair's (40) and the Elite Four's, and
  Brock's (44) is the Elite Four's level, so the next milestone would sit on Janine from Jasmine to Kanto. In Gold
  and Silver this gives Falkner, Bugsy, Whitney, Morty, Chuck, Pryce, Jasmine, Clair, Will, Koga, Bruno, Karen, Lance,
  then Janine, Brock, Lt.Surge, Erika, Misty, Sabrina, Blaine and Blue (Kanto's gyms can be taken in any order, Blue
  last).
- **A gym is done by its badge** (`badge:N`, 1-8 Johto's, 9-16 Kanto's, the bits of `wJohtoBadges` and `wKantoBadges`
  as `Live::badges` holds them), the badge its gym's script gives (`setflag ENGINE_<badge>` in pret/pokegold's
  `maps/*Gym.asm`, Clair's in `maps/DragonsDenB1F.asm`), not its place in the order: Jasmine's MINERALBADGE is
  `badge:5`, Chuck's STORMBADGE `badge:6`, Pryce's GLACIERBADGE `badge:7`, though Chuck and Pryce come first by
  level. `gsguide.cpp` pairs each leader with its badge by name; both numbers are the data file's `sizes`, the leaders'
  trainer classes (`leaderFalkner` ...) and the badges' bits (`badgeZephyr` ...), from pret's constants through
  `gbpk-symbols.txt`. A leader class it doesn't know goes with Johto's and is done by a later milestone.
- **The Elite Four and the Champion are done by a later milestone** (`later`): Gold's and Silver's flags aren't read,
  so a member counts as beaten once a Kanto badge is set. Until then the Guide page's next milestone stays on Will
  after the League is won.
- No places, notes or `opens`: the ROM's trainers say nothing of where each is fought. The hidden items are the
  ROM's, as for Crystal.

**Crystal Clear's** is made the same way (`"guide": "rom-regions"`), with its own classes (ported, *The ROM hacks*):
its post-game Champion and Elite 4 classes aren't on the road. It is open-world (the player starts in Johto or in
Kanto), and every leader's party goes by the badge count (a level for each, 9 with none to 75 with fifteen), so:

- **Order**: the region the save started in, the Elite Four and Lance (their teams fixed, 42 to 50, about eight
  badges' level), then the other region. Kanto is first when the save has more of Kanto's badges than of Johto's
  (the order the badges were won in isn't kept), Johto otherwise, with no badge too. In each region the leaders go
  in their badges' order (Falkner, Bugsy, Whitney, Morty, Jasmine, Chuck, Pryce, Clair; Brock to Blue), as their
  levels don't order them; the Elite Four by level.
- **Levels as they'll be met**: each gym not yet beaten shows the party it will have, the save's badge count and one
  more for each gym not yet beaten before it on the road (`rom.h` `badgeTeam`, 15 at most); a beaten one the count's.
  So from a new game the road reads Falkner at 9 to Blue at 75. The host makes the guide again for the save's badges
  when their count changes, with the parties (*The ROM hacks*), and the Session starts again on it.
- **A gym's id is its badge's** (`gym-9-brock`), whatever the order, so a gym keeps its id when the save's region
  changes the order; its name numbers it on the road ("Gym 1: Brock" in a Kanto start). A gym is done by its badge,
  the Elite Four and Lance by a later milestone, as Gold's and Silver's.

The script refuses what it can't read: a boss that isn't `crBoss(title, where, flag, key[, crLeague(flag)])` with
an optional `{ p -> p.flag(A) && p.flag(B) }` (Crystal Legacy's `clBoss` and `clLeague` the same), or
`clScaledBoss(title, where, flag, key)` for a leader whose helper picks `<key>_<n>` teams by the 16 badges' count, a
rule of another shape, a scaled team the generated file hasn't, a tip that isn't `entry(question, answer[, hint =
...])`, or a `GUIDE_CRYSTAL` or `GUIDE_CRYSTAL_LEGACY` with other bosses, world or pages; for Gen I, a `GuideGen1.kt` whose banks, rule or
wiring of a game's tables differ from what it takes, a boss line that isn't six fields, a boss whose lines differ but
by the team or whose teams' top levels differ, a title that isn't a leader's, an Elite Four member's or the Champion's,
a gym not done by its own badge, a flag outside the event flags and the cave guard, a trade it can't read, or one of a
game's `<prefix>_...` constants it neither takes nor leaves out by name.

## The tests

All but the ROM tests run in `kiwami/tests/ci.sh`, without PokeDaisy, pret or the games:

- **`gbpk-units`** (`kiwami/tests/gbpk-units.cpp`, built from `ui/src/kiwami/gbpk/` without the files that need
  banana-ui's Settings and pages, with upstream's `nds/` logic, model, guide and JSON): which game a ROM is (made-up
  ROMs, plain, in a `.zip` and a solid `.7z`); the data files and `roms.sha1`; the character sets; the memory reader
  replayed over PokeDaisy's 49 captures (*The test captures*); the battle rules through upstream's entry points; the
  ROM readers, the picture decompressions and the maps on made-up ROMs and streams; the guides through upstream's
  loader and `nextMilestone`, and Gold's, Silver's and Crystal Clear's built from a made-up trainer table; the fork's own types (their
  names, colours and chart cells, and upstream's advice naming them). Once by hand at a step that adds a type or
  touches what indexes by one, it is built with `-fsanitize=address,undefined` (the `g++` line in `units.sh` with those
  flags, `-g -O1`, and without `-Werror`, as GCC's `-Wformat-truncation` at `-O1` warns on two `snprintf`s of
  `rom1.cpp` and `rom2.cpp` that can't overflow) and runs clean.
- **`gbpk-ui.sh`**: banana-ui headless at 640x480 and 1024x768, the Settings rows and the game panel (*On the game
  panel*), the Gen-aware blocks by their trace lines, Gen I's and Gen II's captures, and the fork's types' chips on
  the Party page: the headless verb `gbtypes <species> <type> [<type>]` gives a stand-in species types of its own
  before `gbpanel`, and the test counts each chip's colour in the shot.
- **The data's checks**: each script's `--check` against `SOURCES`, the data files' addresses all WRAM or HRAM, the
  reference data's licence files, JSON and absence from the overlay, the scan for the games' names, and the credits
  line `post-build.sh` adds.
- **`gbpk-roms.sh`** on made-up folders: the check of the ROMs' folder (a subfolder's files too) and of the hacks'
  patches.
- **`ui-objects.sh`**: banana-ui built one object a file (`kiwami.mk`) is the same binary as upstream's one call.

Upstream's own tests in `make test` (its GBA and DS pages, logic and guide tests) pass unchanged: the hooks change
nothing for its games, and with both rows Off the renders are `main`'s.

On the user's machine, with the games: `kiwami/tests/gbpk-roms.sh <pokedaisy checkout>` (*The ROMs for the tests*).
On the device: the plans' manual tests, `.workspace/0028-gb-pokemon/plan.md` and
`.workspace/0030-gb-pokemon-hacks/plan.md`.

## The ROMs for the tests

The companion's ROM reader is checked on the player's own ROMs, which are never added to this repository (it is
public, and nothing of the games is in it or in the image). `kiwami/tests/gbpk/roms.sha1` lists what the tests expect,
one line a file: its SHA-1, the folder it goes in (`gb`, `gba`, `nds`), `required` or `optional`, the game, and its
No-Intro name. The SHA-1s are PokeDaisy's (`GameTitles.kt`), which are pret's `roms.sha1` for the games pret has
disassembled; `gbpk-units` checks that the Game Boy lines and the data files' releases are the same, both ways.

The Game Boy and Game Boy Color games go **unpacked** (`.gb`, `.gbc`) in `GB_ROMS`, by default `~/gb-companion/roms`,
or a subfolder of it one level down (the ROM hacks in `romhacks/`, say: a file there is named by its path from the
folder, and a patch beside it, `.bps`, is passed over), outside the repository so that no `git add` can pick one up:

| No-Intro file name | SHA-1 | |
|---|---|---|
| `Pokemon - Red Version (USA, Europe) (SGB Enhanced).gb` | `ea9bcae617fdf159b045185467ae58b2e4a48b9a` | required |
| `Pokemon - Blue Version (USA, Europe) (SGB Enhanced).gb` | `d7037c83e1ae5b39bde3c30787637ba1d4c48ce2` | required |
| `Pokemon - Yellow Version - Special Pikachu Edition (USA, Europe) (CGB+SGB Enhanced).gb` | `cc7d03262ebfaf2f06772c1a480c7d9d5f4a38e1` | required |
| `Pokemon - Gold Version (USA, Europe) (SGB Enhanced) (GB Compatible).gbc` | `d8b8a3600a465308c9953dfa04f0081c05bdcb94` | required |
| `Pokemon - Silver Version (USA, Europe) (SGB Enhanced) (GB Compatible).gbc` | `49b163f7e57702bc939d642a18f591de55d92dae` | required |
| `Pokemon - Crystal Version (USA, Europe) (Rev 1).gbc` | `f2f52230b536214ef7c9924f483392993e226cfb` | required |
| `Pokemon - Crystal Version (USA).gbc` | `f4cd194bdee0d04ca4eac29e09b8e4e9d818c133` | optional |
| `Pokemon - Crystal Version (Australia).gbc` | `a0fc810f1d4e124434f7be2c989ab5b5892ddf36` | optional |
| `Pokemon - Red Version (USA, Europe) (Fast Red) (v1.0) (80C).gb` | `e7bfd2c2245597da5016e682fca8f19665c6cfd0` | optional |
| `Pokemon - Blue Version (USA, Europe) (Fast Blue) (v1.0) (80C).gb` | `5030c1114554207191f2e6ffb1f2920cf3d7c668` | optional |

A file is found by its SHA-1, whatever it is called; a name other than the list's is only noted (older No-Intro sets
write Yellow's `(GBC,SGB Enhanced)`). The two optional Crystals share every address with rev 1, so the ROM tests'
Crystal checks run on each that is there.

Fast Red and Fast Blue are a ROM hack, the same 72-byte patch on Red and on Blue: running with B held, and a faster
bike. It changes `OverworldLoopLessDelay.moveAhead2` and `DoBikeSpeedup` (pret's `home/overworld.asm`), puts its
routine in the zeros before the header (0x00D0-0x00F6), and keeps one flag in WRAM D711, a byte pret's `pokered` leaves
unused; with the header's global checksum, that's all. No RAM address or ROM table the companion reads moves, so they
are read as Red and Blue: their SHA-1s are releases of `red` and `blue`. `kiwami/tests/gbpk/roms.patches` lists each
hack with its retail ROM's SHA-1 and the ranges its patch changes, and the check below compares the two files when both
are there, failing if a byte differs outside those ranges. Another hack, or another version of these, is "Not
supported" until it is checked the same way and added. The ROM hacks read as games of their own are listed by the
SHA-1 of their release's patch applied to the retail ROM it names, all optional: their sixteen are in *The ROM hacks*.

The English releases of the other mainline games PokeDaisy supports are listed too, all optional, for a later
comparison of upstream's guides with PokeDaisy's tables; nothing reads them yet. They go in `GBA_ROMS` (by default
`~/gba-companion/roms`, upstream's own test folder for its GBA companion) and `NDS_ROMS` (by default
`~/nds-companion/roms`): Ruby and Sapphire (USA, and USA, Europe rev 1 and rev 2), Emerald, FireRed and LeafGreen
(USA, and rev 1), Platinum (rev 1), HeartGold, SoulSilver, Black, White, Black 2 and White 2. Which SHA-1 is which
revision of Ruby, Sapphire, FireRed and LeafGreen follows the order of pret's `roms.sha1` and is to be confirmed on the
files themselves. PokeDaisy has no Diamond or Pearl; its non-English releases and the ROM hacks are left out.

The folders are checked, and the ROM reader run on the releases there, with:

```sh
kiwami/tests/gbpk-roms.sh [<pokedaisy checkout>]    # GB_ROMS, GBA_ROMS, NDS_ROMS to look elsewhere
```

It prints a line for each listed file: `ok`, `ok (named <its name>)`, `missing`, or `wrong file: sha1 <...>` for a file
with a listed name and other bytes (a European release, a ROM hack, a bad dump), and names the files the list hasn't.
Then each hack of `roms.patches` that is there is compared with its retail ROM. A required file missing or wrong, or a
hack that differs outside its patch, fails it; the optional files missing and the Game Boy Advance and DS folders
never do. Without
`GB_ROMS`' folder it says it's skipped and succeeds, as in CI, where `kiwami/tests/ci.sh` runs it (and checks it on
made-up folders).

Then it builds `kiwami/tests/gbpk-roms.cpp` and reads each release there through the companion's ROM reader, logging
each file and how long the read took. For Gold, Silver and Crystal (and Crystal Legacy) it checks that all 251
species and moves are named, each with its Pokédex page; Chikorita's base stats, types, evolution, first move, Pokédex category, height and weight; the priorities of
Quick Attack, Vital Throw and Protect; TM01 and HM01's moves; item names and prices; Route 29's morning grass with
Pidgey and Sentret; fishing at New Bark Town and none on Route 29; Falkner's Pidgey Lv 7 and Pidgeotto Lv 9 (Crystal
Legacy's first Falkner: Pidgey Lv 8, Noctowl Lv 10); every
place with wild Pokémon named; every species' front picture drawn, at its base data's size, Chikorita's 5 x 5 tiles,
each with white inside its outline, Pikachu's at least 50 pixels;
both Pokégear maps drawn, New Bark Town on Johto's with its cell naming it, Pallet Town on Kanto's, and every named
place but the special landmark's rooms on a map; every hidden item on a named map with a named item, and more than
50; the game's guide file (Crystal's) loaded with every place found by name and every boss's team the ROM's, at
its level cap; and Gold's and Silver's guide from the ROM's trainers, its 21 milestones in the order above, each gym
done by a badge (Falkner's `badge:1`, Jasmine's 5, Chuck's 6, Pryce's 7, Clair's 8, Brock's 9, Blue's 16) and Will
and Lance by `later`. Crystal Clear's (each of its eight builds): its 21 milestones in Johto's order with no badge and
in Kanto's with Brock's, every gym done by its badge, the levels of the gyms not yet beaten rising along the road
(Falkner 9 to Blue 75), Lance at 50. For Red, Blue and Yellow (Fast Red and Fast Blue as Red and Blue, and Yellow Legacy with its own
values below): all 151 species named with a
learnset and a Pokédex text, all 165 moves; Bulbasaur's base stats, types, level 1 moves, evolution, Pokédex entry
and height and weight; Mew; Clefairy's Moon Stone and Kadabra's trade; Quick Attack's and Counter's priorities;
TM01 and HM01's moves; item names and prices; Route 1's grass with Pidgey and Rattata; the three rods at Pallet Town
and none on Route 1; Brock's Geodude and Onix at Lv 12 and 14 (Yellow's 10 and 12), his Onix with Bide (Yellow's
with Bind and Bide); Lorelei's Lapras with Blizzard; Lick, Ghost, physical; Metapod into Butterfree at 10. Yellow
Legacy's, from its source: Kadabra into Alakazam at 42, Metapod's Harden at 7 past its stray entry, Lick special at 40
power, the Old Rod's Goldeen and Poliwag at 5 and the Good Rod's Horsea and Krabby at 20, Brock's Onix with
Constrict, Bide and Bind, Lorelei's Lapras with Surf, and its hidden items PokeDaisy's (`G1L_AREAS_RAW`). PureRGB's,
from its source at v2.7.7 (each of the six builds): its twelve forms after the 151, Floating Weezing's Poison and
Floating and Hardened Onix's Crystal and Ground; Bulbasaur's last machine Flash; Kadabra by trade or at 37; Quick
Attack and Comet Punch first, none last; Lick at 35; TM01 Ice Punch; Rare Candy at 4000 and the Hyper Ball a ball; the
Old Rod's Magikarp and Goldeen at 10 and the Good Rod's ocean list at Pallet Town, its lake list at Cerulean City;
Lorelei's six, Agatha's Gengar with Thunderbolt, Lance's moveset; and its chart's own types (Water on Crystal 0.5x,
Ground on Floating 0x, Bonemerang on Flying none). Every place with wild Pokémon named; all 151 front pictures (and
PureRGB's forms')
drawn at their own size, Bulbasaur's 5 x 5 tiles and Mewtwo's 7 x 7 (pret's PNGs), each with one palette and white
inside its outline (Pikachu's body); the town map
drawn, Pallet Town's spot on it with its cell naming it, every named place on it; every hidden item on a named map
with a named item, and more than 50; the game's guide file loaded with every place found by name and every boss's
teams the ROM's, at its level cap (the Champion's three). Given PokeDaisy's checkout, every species' gender ratio and
growth rate is compared with its `Gen2SpeciesCrystal.kt`, Crystal's hidden items with its `GuideCrystalGen.kt`'s 85,
by flag and item, and Red's, Blue's and Yellow's with `GuideGen1Gen.kt`'s 53, 53 and 54, by map, flag and item (with
the one on `UNUSED_MAP_6F` besides). The pictures and maps go to `GBPK_ROMS_OUT` (by default
`ui/tests/out/gbpk-roms/`) as PNGs for looking at: a sheet of every species' picture, normal and (Gen II's) shiny, in
the box the game draws it in, and each map.

## What it weighs

Measured at the end of the work (2026-11-13), on this machine's x86-64 build (`make -C ui`, `-O2`; the device's
aarch64 build is of the same order):

| | `kiwami` before | with the companion | |
|---|---|---|---|
| banana-ui, `size` text | 6,190,031 | 6,586,366 | + 396,335 bytes |
| banana-ui, stripped | 6,254,088 | 6,655,496 | + 401,408 bytes |
| the image's `gb-pokemon/` | | 142,763 bytes | 33 KB with `lz4 -9` (the rootfs is LZ4 squashfs) |

The plan expected under 200 KB of code; it is about twice that. By object (`size`'s text, compiled alone), the largest
are `host.cpp` (94 KB: the guides, the hidden items and the pages' glue), `reader.cpp` (71 KB), `rom1.cpp` (66 KB),
`game.cpp` (52 KB, most of it the headless test verbs, built into the device's binary as upstream's are), `games.cpp`
and `rom2.cpp` (50 KB each) and `gsguide.cpp` (41 KB). None of it runs unless a row is On and a Game Boy Pokémon game
starts: the menu's frames, upstream's tests' benches and idle are as before.

The ROM hacks (`.workspace/0030-gb-pokemon-hacks/`), measured on 2026-11-15 on the same machine's x86-64 build, against
the commit before them (`105315b`, built from a copy of its `ui/`):

| | before the hacks | with them | |
|---|---|---|---|
| banana-ui, `size` text | 6,588,286 | 6,722,781 | + 134,495 bytes |
| banana-ui, stripped | 6,655,496 | 6,786,568 | + 131,072 bytes |
| the image's `gb-pokemon/`, its files' bytes | 142,763 (13 files) | 289,503 (24 files) | + 146,740 bytes |
| the same in squashfs | 36,453 | 60,308 | + 23,855 bytes |

The squashfs figures are the folder alone through Buildroot's own `output/rgds-plus/host/bin/mksquashfs` (4.6.1) with
the image's options (`-comp lz4 -Xhc -b 128K`: the defconfigs' `BR2_TARGET_ROOTFS_SQUASHFS4_LZ4` and
`BR2_TARGET_ROOTFS_SQUASHFS_EXTREME_COMP`), and `-nopad`, as the image pads once for all of it. The hacks' eleven
files are 124,700 bytes (15,011 in squashfs alone); the rest is `SOURCES` (+ 11,169) and the retail games' data files'
new keys (+ 22,040: their items, types, split and chart's place, and Gen II's guide classes and badges).

The plan expected under 150 KB of data, which it is, and under 100 KB of code, which it is a third over. By object
(`size`'s text), the growth: `games.cpp` 33.6 KB (the data files' new sections, the releases' own addresses),
`rom1.cpp` 32.5 KB (Yellow Legacy's and PureRGB's layouts), `rom.cpp` 22.1 KB (the chart, PureRGB's rules and
switched types, Crystal Clear's parties by badges), `game.cpp` 14.8 KB (the headless verbs), `host.cpp` 11.1 KB,
`reader.cpp` 9.6 KB, `rom2.cpp` 7.3 KB, and under 4 KB each for the rest. As before, none of it runs unless a row
is On and a Game Boy Pokémon game starts.

While a game plays, with its row On: the whole ROM kept for the pages' look-ups (1 MB for Gen I, 2 MB for Gen II), read
once on its own thread in about a millisecond; one set of memory reads every 250 ms, about 1.2 KB (Gen I) or 1.3 KB
(Gen II), the next only once the last is answered (PureRGB's switches a few bytes more); upstream's session thread;
the sprites decoded when a page shows them. A copy of the ROM's tables is made only when PureRGB's switched species or
Crystal Clear's badge count change.

In the repository, not the image (bytes of the committed files): `ui/src/kiwami/gbpk/` 313 KB, `kiwami/tests/gbpk/`
1.8 MB (PokeDaisy's captures; 0.9 MB more with the hacks', most of it their 22), `kiwami/tools/` 501 KB,
`kiwami/data/pokedaisy/` 1.2 MB.

## What it doesn't do

- **Other releases and hacks**: the releases in other languages (the European Yellows' among them), every ROM hack
  but Fast Red, Fast Blue and *The ROM hacks*' sixteen releases, and another version of one of those, are "Not
  supported" (a version is added as *Adding a version* says). The rest of PokeDaisy's Game Boy hacks are later
  features of their own: Polished Crystal, close to a new generation (Fairy, the physical/special split by move,
  abilities, natures, 9-bit species ids, sixteen builds), and Prism (four new types, Gas, Sound, Tri and Prism,
  invented species, Huffman-packed text).
- **Crystal Legacy's gyms that follow the badges**: Chuck's, Jasmine's and Pryce's milestones show the team for the
  badge count the story's order has there (*The guides*); taken in another order, the gym fields another of its
  teams, which the milestone's tips name with their top levels.
- **Crystal Clear's Arena**: its trainers' parties are the save's badge count's, but the Arena's choice of level
  (WRAM DC19), which the game takes instead there, isn't followed. A name in its text from WRAM (`<PLAYER>`) shows as
  nothing, as Crystal's.
- **PureRGB's forms** show their base's types on the Party and Team pages and in the team advice (*The ROM hacks*), and
  its real MissingNo. isn't shown in a trainer's team.
- **PureRGB's rules not followed** (*The battle rules*):
  - the eight moves whose power or effect the battle decides (`RemappableMoves`' first eight, by `ModifierFuncs`):
    Sing, DoubleSlap, Explosion, Selfdestruct, Firewall (Kinesis), Toxic, Skull Bash and Filthy Slam (Slam) are
    judged at their listed power;
  - a form's Ghost moves go by its base species' stats (upstream's `Fighter` has no form): Winter Dragonair's Barrage,
    special in the game (its Special 130 above its Attack 84), is judged physical, as Dragonair's; every other form
    splits as its base does;
  - the signature moves' accuracy (Hypnosis 85 %, Fire Blast and Blizzard 100 %), as upstream's logic takes none;
  - the volcano's Magmar and Moltres, whose catch rate the battle sets to 17 (`engine/battle/volcano_battle_init.asm`),
    are judged by their species' rate.
- **English labels**: the fork's new labels (DV, Stat exp., Special, the rows) show in English in every language.
- **Gen I's Team score** counts 17 types (*The battle rules*).
- **Gold's, Silver's and Crystal Clear's guides** have no places or flags: the Elite Four and the Champion are done by a
  later milestone. Crystal Clear's takes the region with more of the save's badges as the one it started in, and its
  post-game bosses aren't on it.
- **Hidden items are always listed**, found or not, as upstream's companions list theirs.
- **Swarms** aren't listed (*Reading the ROM*); critical hits, Reflect, Light Screen and weather aren't counted.

If upstream ships a Game Boy companion of its own, the fork's is retired at that merge: its hooks, its rows and its
data files go, and this file says what of it upstream's lacks (`docs/FORK.md`, *Taking in upstream*, point 3).
