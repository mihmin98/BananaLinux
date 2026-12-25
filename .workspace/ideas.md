# Ideas kept for later

Work the user wants to keep but not start, nor have as GitHub issues yet (25 December 2026). Each part is the text of an
issue, ready to be created when the user asks for it; it then leaves this file. The older notes some of them point to
are in `follow-ups.md`.

## What still needs real use on the handheld

Features whose device tests were skipped, or only looked at quickly. Their automated tests pass, but nothing here was
seen working as its plan describes. When a bug turns up in one of them, don't assume it ever worked on the device.

A line is ticked once it has been seen working on the handheld (an RG DS Plus), with the date and the image's version.
The test numbers are those of each feature's plan, in `.workspace/<NNNN>-<name>/plan.md`, with the exact steps and
logs.

**Power scaling** (`0043-power-scaling`)
- [ ] The setting off: clocks as before (M1)
- [ ] A PlayStation game (M4)
- [ ] A PAL (50 Hz) game (M5)
- [ ] Fast-forward, limited and unlimited (M6)
- [ ] BananaFront games (M8), and its panel at 50 Hz
- [ ] Nintendo 64 games keep their fixed clocks (M9)
- [ ] FinalBurn Neo's systems
- [ ] Battery with it off and on (M14)

**Aria of Sorrow companion** (`0047-aria-companion`; M1 and M3 as quick checks on 25 December 2026)
- [ ] A boss's fight: Enemies by itself, the HP falling, the page before back after it (M4). The enemies' memory was
  never read from a running game
- [ ] With *Game companion* off (M1); three items and two souls got from Now (M3)
- [ ] Picking rooms, zooming and dragging with a finger (M2)
- [ ] A state saved and loaded, another slot (M5); after a sleep (M6)
- [ ] The game's speed with Enemies showing (M7)
- [ ] BananaFront (M8)
- [ ] A new game, Julius mode and Boss Rush: checked headless only, not planned on the device

**RetroArch shaders** (`0040-shader-precision`)
- [ ] LCD, Sharp and CRT from Settings (M1)
- [ ] 60 fps with `zfast_crt_nogeo_svideo` and with LCD (M3)

**RetroArch's newer build** (`0007-retroarch-master`; everything but the baseline's speed was skipped)
- [ ] Speed of the ten game and core pairs (M4, M5)
- [ ] Audio latency at 32, 64 and 128 ms (M6)
- [ ] Sleep in a game, on battery and charging (M7, M8)
- [ ] VSync off, fast-forward (M9)
- [ ] The game panel's tiles (M10)
- [ ] RetroAchievements: signing in, an unlock (M11)
- [ ] File sharing hides the keychain file (M12); Reset RetroArch with one (M14)
- [ ] RetroArch hotkeys off (M13)
- [ ] Quick resume, `.7z` games, a shader on and off (M15)

**RomM** (`0039-romm-home-server`, `0022-romm-sync-memory`)
- [ ] The save synced before a game: the wait at most 5 s (M5)
- [ ] A large library: memory and times in `sync.log` (0039's M6, 0022's M1 to M4)
- [ ] ROMs found under another name (M8), a failed install (M9)
- [ ] The BIOS page's download progress (M10)

**Status on the game panel** (`0036-panel-status`; one quick check for all of it)
- [ ] Charging and unplugging (M3)
- [ ] Wi-Fi and Tailscale dropping (M4)
- [ ] After a sleep (M5)
- [ ] The dimmed panel, and the layout with everything shown (M6 to M9)

**Tailscale's icon** (`0034-tailscale-icon`; reported working, no logs)
- [ ] After a sleep, and with Wi-Fi off (M4, M5)
- [ ] Waiting for approval, logged out, key expired (M3, M8)

**Tailscale** (`0001-tailscale`)
- [ ] Device approval, and a login with a key (M3, M4)
- [ ] Off after a restart (M6), Wi-Fi off and on (M8)
- [ ] File sharing over the tailnet, without the login's state in it (M9)
- [ ] Reaching other devices from the handheld (M10); another name (M11); logging out (M12)
- [ ] Shutting down (M13), battery (M14) and games (M15) with it on, a wrong clock (M17)

**Game Boy Pokémon companion** (`0028-gb-pokemon`, `0030-gb-pokemon-hacks`)
- [ ] Challenge mode kept over a restart (0028's M12)
- [ ] The ROM hacks: each one's battle, party, map and guide in real play (0030's M1 to M7, a quick check)

**More cores** (`0006-more-cores`)
- [ ] SameBoy: battery saves and states kept apart from the other cores' (M4, M5), achievements (M9)
- [ ] SameBoy in BananaFront, without threaded video: its speed

**The image after December's merges**
- [ ] `python3 tools/banana-gpt.py` on a new image says "Already normalized"

## Power scaling for each system

Power scaling (Settings > Other systems) is one switch for every system but the Nintendo 64. Upstream's Settings now
has a page for each system and each game, so it could be on where it helps and off where upstream's fixed clocks are
tuned: PlayStation and FinalBurn Neo games run on a profile with a floor for RetroArch, which Power scaling replaces,
and that was never measured.

First measure both with Power scaling on (`/data/banana/logs/kiwami-clocks.log`). If they run well, this is only a
nicety. If they don't, a row on each system's page is enough to start; a row for each game can follow.

The pros, cons and risks are in `.workspace/follow-ups.md`, *Power scaling per system*.

## The status bar's two gaps: the Parental controls pill, and Tailscale's icon in Glass and Plaza

Two gaps in the status bar:

- With Tailscale's icon and the Parental controls' time pill both showing, the pill is about an icon's width off centre and can
  touch the icon: its place is worked out before the fork moves that part of the bar.
- The Glass and Plaza themes draw a status bar of their own, so Tailscale's icon isn't there.

The pill is the smaller of the two, and can be fixed alone.

## Updates from the fork's own releases

Updates over the network are off in the fork's image, since upstream's would replace it. Upstream can now take updates
from another repository's releases (`update_repo`), so the fork could update itself from its own.

It needs published releases with the update packages and their checksums under upstream's names, a version scheme that
upstream's comparison orders correctly, and the setting where the update script reads it. Only worth doing once the
fork publishes releases. The details are in `.workspace/follow-ups.md`, *Updates from the fork's own releases*.

## RetroAchievements: C64 and ZX Spectrum games, and one set of game hashes

The fork's RetroAchievements pages and upstream's own Achievements page have grown side by side:

- Commodore 64 and ZX Spectrum games, which upstream added since, aren't in the fork's *Games on this card*.
- Both work out each game's hash and keep it, in two caches, and `.zip` and `.7z` games are read by two different readers.

Add the two systems, and look at whether the fork can use upstream's hashes.

## Shorter help texts in the fork's settings

Upstream's Settings rows now have one short sentence of help, and a hint for each value. Several of the fork's rows
still have a paragraph (Tailscale, Show sync times, Installs from RomM, the Pokémon companions). Shorten them the same
way, and mark names in them so that translations leave them alone, as upstream does.

## Repairing a card flashed with a fork image

On a card flashed from a fork image older than 18 December 2026, Windows can damage the boot loader when it "repairs"
the card's partition table. Images built since then are safe; an update package doesn't change the partition table, so
an older card stays exposed until it is flashed again.

Upstream's repair tool, `tools/banana-gpt.py --recover`, only accepts the boot loaders of upstream's own releases, so
it refuses every fork card. Let it take the boot loader of the build that flashed the card (its `u-boot-rockchip.bin`).

## Home server: "game not matched on the server", and a save that isn't synced

After a game, the menu can say "Save up to date: <game>: 1 game not matched on the server" (seen on 25 December 2026
with a Game Boy Advance game as a `.7z` file). It doesn't mean that the server lacks the game. It is found there by its
file's name, but its contents seem to be others, so **its save is not synced**, in either direction
(`ui/src/sync_romm.cpp`, `resolve()`). `sync.log` says which game: "not synced, not the server's ROM (other bytes)".

The likely cause, from the code and not yet confirmed on the card: a `.7z` can hardly ever match. RomM's MD5 of an
archive is of what is inside it, while `fileMatches()` (`ui/src/save_paths.cpp`) looks inside a `.zip` only and takes the
MD5 of any other file as it is. A `.7z` that banana-sync itself installed matches by the hash it kept; one copied by
hand doesn't. `.7z` games on the cartridge systems are the fork's own addition, and the fork can already read the
checksums inside one (`ui/src/kiwami/ra7z.cpp`).

To do:

- confirm it with `sync.log` and what the server lists for the game (`archive_members`, the MD5), and look for other
  causes: another release or a patched ROM, an `.m3u`'s discs, a zip64;
- match a `.7z` by its contents, as a `.zip` is, also where the fork finds renamed games (`hashes.h` leaves all
  archives out);
- have the menu say it as it is: "Save not synced", which game and why, never "Save up to date";
- go through the sync's other messages for the same: a note that hides that something wasn't done.

## RetroArch on an RG DS Plus gets the other model's controller profile

Each game started in RetroArch logs `run-retroarch: line 328: /usr/libexec/banana/board: Permission denied` (seen on an
RG DS Plus, 25 December 2026, in `/data/banana/logs/banana-ui.log`). The script `system/rootfs/usr/libexec/banana/board`
says which handheld this is, but it isn't marked executable in git (mode 100644), on `main` as well: it is upstream's.
Without its answer `joypad_dir()` in `run-retroarch` takes the profile of the RG DS, with two sticks, instead of the
one-stick one, for every system but the Nintendo 64, which has the one-stick one anyway.

Mark it executable, with a check that every script that is run by its path is. What the wrong profile does in a game isn't
known: compare the right stick and the hotkeys before and after. PortMaster's `mod_BananaOS.txt` runs the same script.
As an upstream file it stays changed until upstream does the same; it could be offered to them.

## The fork's checks, faster

`kiwami/tests/ci.sh` runs its checks, about forty, almost all one after another. It takes long mostly for that: the
computer is nearly idle meanwhile (a load of 1.7 on 16 cores while it configured the boards, 25 December 2026).

Run the ones that don't depend on each other side by side: the RomM and sync tests, the pages' tests (`*-ui.sh`), the
unit tests with their compilers, and the three boards' configurations. The scripts mostly have a temporary or an output
folder of their own already. To keep:

- every check runs, a failure of any fails the whole, and each one's output stays together and names it;
- no more at once than the computer has cores, and room for a build next to it;
- tests that wait for a stand-in server mustn't fail because the computer is busy: run the whole several times over.

Measure each check first: the longest one sets how fast the whole can get. `ui/tests/run.sh` is in the next
part.

## Faster reviews

A review of a feature in the menu takes 18 to 20 minutes, and the Aria of Sorrow companion needed five. The reviewer
runs the suites side by side, so it waits for the longest: `ui/tests/run.sh`, about 14 minutes, against about 10 and a
half for `ci.sh` (25 December 2026). Faster checks of the fork alone (the part above) only help the reviews that leave
the menu out. What would help, the cheapest first:

- **Fewer rounds**: when a finding is one of a kind (something left from the state before, a case nobody thought of),
  look for all of its kind before fixing it. Rounds 2 to 4 of the companion each found another one. A line in
  `banana-develop`'s part on the review.
- **Later rounds that check less**: a round after a fix runs the checks of what changed since the commit reviewed
  last, and the whole suites once, at the round that passes. A line in `banana-reviewer` and `banana-develop`. The
  risk: a fix that breaks something far away is seen one round later.
- **A build that is reused**: each round builds banana-ui from nothing in its own worktree. A compiler cache
  (`ccache`) would keep what didn't change, without the reviewer trusting the author's build. Measure how long the
  build takes of the whole first.
- **The menu suite in parts**: `ui/tests/run.sh` is one script of about 1500 lines, both screen sizes one after the
  other, then the sync tests, which often sleep while a stand-in server answers. Its parts share `ui/tests/out` and
  delete each other's files, so each needs a folder of its own before two can run at once; then the two sizes and the
  sync tests are the first to separate. It is upstream's script: a change in the fork meets upstream's at each merge,
  so it is better offered to upstream, or done from outside by a runner of the fork's that leaves the script alone.
  All its checks must still run, and pass several times over on a busy computer.

## Smaller, or without an owner

- The fork's icons (RetroAchievements' logo, the trophy, Tailscale, Power scaling) as 64-pixel ones in upstream's style:
  needs someone to draw them.
- `make fuzz` with the fork's own sources.
- Aria of Sorrow companion (`0047-aria-companion`, its last review's notes): an area lit from Souls with nothing left to
  get can't be put out on Map, and Now stays on the one area it was opened for when another state is loaded.
- Issue #21, per-system and per-game settings: upstream seems to have added most of it in 0.7.0. Compare the two, and
  close it or cut it down to what is missing.
