#!/bin/sh
# The fork's checks, as a step in CI after upstream's (which cloned Buildroot), or by hand:
#   kiwami/tests/ci.sh [--full] <buildroot dir>
# --full: the identity check (ui-objects.sh) also when nothing it reads has changed since it last passed in this checkout
set -e
IF_CHANGED=--if-changed
[ "$1" != --full ] || { IF_CHANGED=''; shift; }
BR=$(cd "$1" && pwd)
cd "$(dirname "$0")/../.."

# the fork's shell scripts parse, the vendored C libraries are unchanged, the stand-in RetroAchievements server compiles
kiwami/tests/sources.sh

# the Tailscale helper, against stand-ins
kiwami/tests/tailscale-helper.sh

# the fork's cores' RetroArch overrides, in a made-up config folder, and run-retroarch's hook
kiwami/tests/core-overrides.sh

# the fork's cores in ra-coreopts (SameBoy's palette and colour correction), through a copy on a made-up card, and its hook
kiwami/tests/coreopts.sh

# RetroArch master's credentials file folded back into retroarch.cfg, on a made-up card, and ra-secrets' hook
kiwami/tests/ra-keychain.sh

# Power scaling's launch script, sourced with a made-up settings.conf and devfreq (off, on, N64, no GPU), and
# run-retroarch's hook
kiwami/tests/clocks.sh

# the unit tests: banana-ui's code of the fork's that needs no screen, the status bar's backend, the game panel's status
# strip, Power scaling's governor, and the Game Boy Pokémon and Aria of Sorrow companions'
kiwami/tests/units.sh

# the Aria of Sorrow companion's rules file was made by the committed tool, ROM reader and corrections (the ROM isn't
# needed to tell), under 64 KB
kiwami/tools/aria-rules.sh --check

# banana-ui compiled one file per call (ui/src/kiwami/kiwami.mk) is byte for byte upstream's one g++ call, with the
# host's g++, and a change rebuilds what it should; when banana-ui's libraries are there, as make ui needs (the
# compilers' warnings, upstream's code's, shown only on a failure). Then what its skip rests on: what changes its key,
# and its record gone after a failure
T=$(mktemp -d)
kiwami/tests/ui-objects.sh $IF_CHANGED > "$T/log" 2>&1 || { tail -n 40 "$T/log" >&2; exit 1; }
grep '^ui-objects' "$T/log"
rm -rf "$T"
kiwami/tests/ui-objects-record.sh

# the comparison of two builds' images (kiwami/tests/image-compare.sh), its rules on made-up data: each kind of noise
# excused, each planted difference reported
python3 -I kiwami/tests/image-compare.py --self-test

# the audit of the libraries packages link against what they declare (kiwami/tests/deps-audit.py), on a made-up output
# built with the host's cc: an undeclared library reported, a declared, virtual or allowed one not, lists read right
if command -v cc >/dev/null && command -v readelf >/dev/null; then
    python3 -I kiwami/tests/deps-audit.py --self-test
else
    echo "deps-audit: skipped, no cc or readelf"
fi

# the check of RetroArch's GLSL shaders (kiwami/tests/glsl-precision.py), each .glsl's two stages as RetroArch compiles
# them on GLES 3, on made-up shaders: a macro defined twice, uniforms at two precisions (GLSL ES 1.00 and 3.00, declared
# or by default), the version mapping, known faults excused and gone. Then libretro's shaders at upstream's pin through
# upstream's install outside Buildroot (kiwami/tests/glsl-shaders.sh): failing the check alone, passing it with the
# fork's hook (kiwami/glsl-shaders.mk), libretro's but the vertex stages it raised, and its stops
if command -v glslangValidator >/dev/null; then
    python3 -I kiwami/tests/glsl-precision.py --self-test
    kiwami/tests/glsl-shaders.sh "$BR"
else
    echo "glsl-precision: skipped, no glslangValidator (glslang-tools)"
fi

# the Game Boy Pokémon companion's committed data, and PokeDaisy's reference data
kiwami/tests/gbpk-data.sh

# upstream's definition of Castlevania: Aria of Sorrow as the fork corrects it (docs/FORK.md, Upstream's files changed
# without a hook): this game's souls, bosses and ending, and their Spanish
python3 -I kiwami/tests/aria-definition.py

# the check of the player's ROMs, then the ROM reader on them (skipped without ~/gb-companion/roms), then the check on
# made-up folders
kiwami/tests/gbpk-roms.sh
kiwami/tests/gbpk-roms-madeup.sh

# upstream's stand-in RomM on a port of its own (kiwami/tests/fake-romm-port.py), as the tests below start it: eight at once
python3 -I kiwami/tests/fake-romm-port.py --self-test

# RomM's game list in banana-sync: 200 a page and its progress, each game kept small, against a large made-up library
kiwami/tests/romm-list.sh

# Home server > Show sync times: banana-sync's phases, its times file and the report's times
kiwami/tests/sync-times.sh

# RomM's BIOS files in banana-sync: the pairing's scopes, the list, the downloads into bios/ and DraStic's folder
kiwami/tests/romm-bios.sh

# One game's sync in banana-sync without listing its system: its remembered RomM id, else RomM's name search, else the
# listing (with the Home server rework's own outcome)
kiwami/tests/romm-lookup.sh

# Sync now in banana-sync finding the card's ROMs under another name by their contents (sizes, then MD5s, read once):
# the alias, its save in the game's slot, the ambiguous cases left alone, the sync before it by its remembered id
kiwami/tests/romm-hash.sh

# RomM's game list kept on the card by banana-sync and brought up to date: RomM's ids and the changes since the last
# listing, renamed, deleted and added games in RomM's name order, a new system, the full listings, Forget
kiwami/tests/romm-incremental.sh

# Games sent from RomM's web page, in banana-sync: the device's capability (refused for a pairing not the device's
# own), the requests claimed at Sync now and on Wi-Fi, brought through Get games' list and reported done,
# already_installed or failed, those left waiting (the second SD card out, a failed download), off asking nothing
kiwami/tests/romm-installs.sh

# Show sync times in banana-ui's Settings, headless, when banana-ui is built: the line under Sync now's bar and the row
if [ -x ui/banana-ui ]; then kiwami/tests/sync-times-ui.sh; else echo "sync-times-ui: skipped, no ui/banana-ui (make ui)"; fi

# Home server > BIOS in banana-ui's Settings, headless, when banana-ui is built: the row (a paired RomM's), the list,
# ticks, the download asked for, RomM's errors, Wi-Fi off, touch
if [ -x ui/banana-ui ]; then kiwami/tests/romm-bios-ui.sh; else echo "romm-bios-ui: skipped, no ui/banana-ui (make ui)"; fi

# Home server > Installs from RomM in banana-ui's Settings, headless, when banana-ui is built: the row (a paired RomM
# 5.4's), its setting and banana-sync's kiwami installs on|off, a refused On put back, a failed Off kept, Wi-Fi off
if [ -x ui/banana-ui ]; then kiwami/tests/romm-installs-ui.sh; else echo "romm-installs-ui: skipped, no ui/banana-ui (make ui)"; fi

# Tailscale in banana-ui's Settings, headless, when banana-ui is built (CI builds it before)
if [ -x ui/banana-ui ]; then kiwami/tests/tailscale-ui.sh; else echo "tailscale-ui: skipped, no ui/banana-ui (make ui)"; fi

# Tailscale's icon in the status bar, headless on the real engine, when banana-ui is built: off and on, the shift, room
# before the date, the rest of both screens unchanged, the other themes
if [ -x ui/banana-ui ]; then kiwami/tests/tailscale-icon-ui.sh; else echo "tailscale-icon-ui: skipped, no ui/banana-ui (make ui)"; fi

# the fork's cores in Settings > Other systems, headless, when banana-ui is built
if [ -x ui/banana-ui ]; then kiwami/tests/cores-ui.sh; else echo "cores-ui: skipped, no ui/banana-ui (make ui)"; fi

# the RetroAchievements group in Settings and the grid scrolling to it, headless, when banana-ui is built
if [ -x ui/banana-ui ]; then kiwami/tests/ra-ui.sh; else echo "ra-ui: skipped, no ui/banana-ui (make ui)"; fi

# the Game Boy Pokémon companion in banana-ui, headless, when banana-ui is built: its Settings rows, the game panel's
# pages for Crystal fed PokeDaisy's captures, a ROM it doesn't know, upstream's panel after it
if [ -x ui/banana-ui ]; then kiwami/tests/gbpk-ui.sh; else echo "gbpk-ui: skipped, no ui/banana-ui (make ui)"; fi

# the Castlevania: Aria of Sorrow companion in banana-ui, headless, when banana-ui is built: its Settings rows, its pages
# on a made-up game taking the panel once the ROM is known, beside upstream's game companion and without it
if [ -x ui/banana-ui ]; then kiwami/tests/aria-ui.sh; else echo "aria-ui: skipped, no ui/banana-ui (make ui)"; fi

# Power scaling's row in Settings > Other systems, headless, when banana-ui is built: after Frontend, Off, A writes it
if [ -x ui/banana-ui ]; then kiwami/tests/power-scaling-ui.sh; else echo "power-scaling-ui: skipped, no ui/banana-ui (make ui)"; fi

# Status on the game panel in banana-ui, headless, when banana-ui is built: its Second screen row, the strip on the
# tiles view (the minute, the battery and network read every 10 s, the most crowded strip, Light, six tiles), and the
# keyboard and the companion's pages as with it off
if [ -x ui/banana-ui ]; then kiwami/tests/panel-status-ui.sh; else echo "panel-status-ui: skipped, no ui/banana-ui (make ui)"; fi

# post-build.sh on made-up target folders: the share script's vetoes, SFTP's hidden files, the systems list left alone,
# PokeDaisy's credit, over-the-air updates off
kiwami/tests/post-build-test.sh

# the top Makefile's board build (kiwami/build.sh) in each mode, against made-up outputs
kiwami/tests/build-mode.sh

# RetroArch's master behind the fork's pin: the guard on copies of upstream's RetroArch, each move caught
kiwami/tests/retroarch-pin.sh --self-test

# every board configures with the fork's options, its RetroArch the fork's pin and, with the option off, upstream's; and
# with KIWAMI_SERIAL=1, without per-package directories, as upstream's
for b in rgds rgds_plus universal --serial; do kiwami/tests/board-config.sh "$BR" $b; done
