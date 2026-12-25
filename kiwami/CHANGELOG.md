# What the fork changes

What someone using this fork's image notices, beside upstream's own release notes (`README.md`), newest first. The fork
publishes no releases and keeps upstream's version number, so each part is under the upstream version the image had
when the part came in; a later image has everything below it. How a feature works is in its folder in `.workspace/`.

A feature's lines are added in its final check, a small change's in its own commit: what is new, where its setting is,
and what it is by default.

## On upstream's 0.7.0 (since 18 December 2026)

- **Companion for Castlevania: Aria of Sorrow** (#47), the USA release, on the second screen while it plays in RetroArch
  or BananaFront: the castle's map and a look inside its rooms, what can be got now with the souls you have, every soul
  and its odds, the enemies with a boss's HP in its fight, gear and progress. Julius mode and Boss Rush have pages of
  their own. Settings > Other systems > Second screen > *Castlevania: Aria of Sorrow*, off by default; it takes the
  place of the Game companion's pages for this game. *Aria of Sorrow: spoilers* is *Hidden* by default: what you haven't
  found or met shows as its kind and area alone.
- **Game companion's pages for Aria of Sorrow**: they no longer describe another game's souls.
- **Game Boy colours with SameBoy**: the *Game Boy palette* and *Colour correction* rows of Settings also apply when
  SameBoy is the emulator.
- **RetroAchievements account**: the fork's RetroAchievements group takes the place of upstream's account row in System,
  so there is one place to sign in.

## On 0.5.3.4 (13 to 18 November 2026)

- **RetroArch shaders** (#40): hundreds of shader presets that failed with "Failed to compile shader" load again.
- **Power scaling** (#43): RetroArch and BananaFront games raise the CPU's and GPU's clocks only as far as the game
  needs. Settings > Other systems > *Power scaling*, off by default. Nintendo 64 games keep their fixed clocks.
- **RomM** (#39), in Settings > Network > Home server, with a RomM server paired:
  - *BIOS*: BIOS files for the DS, the Game Boy Advance and the PlayStation, downloaded from RomM.
  - *Installs from RomM*: games sent to the handheld from RomM's web page (RomM 5.4 or newer). Off by default.
  - A game's save is synced before it starts without going through the whole library, ROMs under another name are found
    by their contents, and later syncs ask only for what changed.
- **Status on the game panel** (#36): the time, battery, network and time played, in place of the hint line. Settings >
  Other systems > Second screen, off by default.
- **Tailscale's icon** (#34) in the status bar while the handheld is in its tailnet, in the Dark and Light themes.
- **Pokémon companion for the Game Boy and Game Boy Color** (#28, #30): Red, Blue, Yellow, Gold, Silver and Crystal, and
  the ROM hacks Crystal Legacy, Yellow Legacy, PureRed, PureBlue, PureGreen and Crystal Clear. Settings > Other systems
  > Second screen, a row for each system, off by default. The versions it knows are in `kiwami/GB-POKEMON.md`.

## On 0.5.2.2 (3 November 2026)

- **Sync times** (#24): how long a RomM sync's step has taken and has left. Settings > Network > Home server > *Show sync
  times*, off by default.
- **Large RomM libraries** (#22): a sync no longer uses up the handheld's memory and freezes it.

## On 0.5.0.1 (31 October to 2 November 2026)

- **Updates over the network** are off, as upstream's would replace the fork's image. Update packages copied to the card
  still install.
- Games on the second SD card are found when the card is mounted during the boot animation.

## On 0.4.2 (24 October 2026)

- **RetroAchievements group in Settings** (#19): signing in and out with remembered accounts, the account's stats, a
  game's achievements, and Softcore or Hardcore.
- **RetroArch** (#7) is a newer build (`71f521e`) than its last release, v1.22.2.

## On 0.4.1 (21 and 22 October 2026)

- **More cores** (#6): Mesen, SameBoy and Genesis Plus GX can be picked for their systems in Settings > Other systems.
  Upstream has Mesen and Genesis Plus GX itself since; SameBoy is still the fork's.
- **7z ROMs** (#3): `.7z` games are listed and played on the cartridge systems. Upstream does this itself since.

## On 0.4.0 (20 October 2026)

- **Tailscale** (#1): the handheld in your tailnet, switched on and logged in from Settings > Network > *Tailscale*. Off
  by default.
