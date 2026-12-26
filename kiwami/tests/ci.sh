#!/bin/sh
# The fork's checks, as a step in CI after upstream's (which cloned Buildroot), or by hand:
#   kiwami/tests/ci.sh [-j <n>] [--full] [-v] <buildroot dir>
# They run side by side (kiwami/tests/run-checks.sh), <n> at once, by default half the computer's threads, and all of them
# even when one fails. A line for each as it ends, then the whole output of those that failed, what was skipped, and the
# totals. --full: the identity check (ui-objects) also when nothing it reads has changed since it last passed in this
# checkout, which skips it otherwise. -v: the outputs of the checks that passed too. Each check also runs by hand; a new
# one is a line in the list below.
set -e
usage() { echo "usage: $0 [-j <n>] [--full] [-v] <buildroot dir>" >&2; exit 2; }
JOBS='' VERBOSE='' IF_CHANGED=--if-changed BR=''
while [ $# -gt 0 ]; do
    case $1 in
    -j) [ $# -ge 2 ] || usage; JOBS=$2; case $JOBS in ''|0*|*[!0-9]*) usage ;; esac; shift ;;
    -v) VERBOSE=-v ;;
    --full) IF_CHANGED='' ;;
    -*) usage ;;
    *) [ -z "$BR" ] && [ -d "$1" ] || usage; BR=$(cd "$1" && pwd) ;;
    esac
    shift
done
[ -n "$BR" ] || usage
export BR	# (for the commands in the list)
cd "$(dirname "$0")/../.."

# the vendored C that several checks link, built once before they start (each asks for it again, and finds it done)
make -s -C ui kiwami-c

# check <name> <command>: a line of the list. The command runs in the repository's folder, with a new TMPDIR of its own
check() { printf '%s\t%s\n' "$1" "$2"; }
# ui <name>: kiwami/tests/<name>.sh, when banana-ui is built
ui() {
    if [ -x ui/banana-ui ]; then check "$1" "kiwami/tests/$1.sh"
    else check "$1" "echo '$1: skipped, no ui/banana-ui (make ui)'"; fi
}
list() {
# The longest first, so that none of them starts last and is waited for alone.

# banana-ui compiled one file per call (ui/src/kiwami/kiwami.mk) is byte for byte upstream's one g++ call, with the
# host's g++, and a change rebuilds what it should; when banana-ui's libraries are there, as make ui needs
check ui-objects "kiwami/tests/ui-objects.sh $IF_CHANGED"

# the check of the player's Game Boy Pokémon ROMs, on made-up folders
check gbpk-roms-madeup kiwami/tests/gbpk-roms-madeup.sh

# the Tailscale helper, against stand-ins
check tailscale-helper kiwami/tests/tailscale-helper.sh

# Home server > Show sync times: banana-sync's phases, its times file and the report's times
check sync-times kiwami/tests/sync-times.sh

# every board configures with the fork's options, its RetroArch the fork's pin and, with the option off, upstream's
for b in rgds rgds_plus universal; do check "board $b" "kiwami/tests/board-config.sh \"\$BR\" $b"; done

# the Castlevania: Aria of Sorrow companion in banana-ui, headless, when banana-ui is built: its Settings rows, its pages
# on a made-up game taking the panel once the ROM is known, beside upstream's game companion and without it
ui aria-ui

# Games sent from RomM's web page, in banana-sync: the device's capability (refused for a pairing not the device's
# own), the requests claimed at Sync now and on Wi-Fi, brought through Get games' list and reported done,
# already_installed or failed, those left waiting (the second SD card out, a failed download), off asking nothing
check romm-installs kiwami/tests/romm-installs.sh

# One game's sync in banana-sync without listing its system: its remembered RomM id, else RomM's name search, else the
# listing (with the Home server rework's own outcome)
check romm-lookup kiwami/tests/romm-lookup.sh

# RomM's game list in banana-sync: 200 a page and its progress, each game kept small, against a large made-up library
check romm-list kiwami/tests/romm-list.sh

# the check of the player's ROMs, then the ROM reader on them (skipped without ~/gb-companion/roms). Its pictures go in
# the check's folder: ui/tests/out/, where they go by hand, is deleted by ui/tests/run.sh when it starts
check gbpk-roms 'GBPK_ROMS_OUT=$TMPDIR/pictures kiwami/tests/gbpk-roms.sh'

# the Game Boy Pokémon companion in banana-ui, headless, when banana-ui is built: its Settings rows, the game panel's
# pages for Crystal fed PokeDaisy's captures, a ROM it doesn't know, upstream's panel after it
ui gbpk-ui

# RomM's BIOS files in banana-sync: the pairing's scopes, the list, the downloads into bios/ and DraStic's folder
check romm-bios kiwami/tests/romm-bios.sh

# RomM's game list kept on the card by banana-sync and brought up to date: RomM's ids and the changes since the last
# listing, renamed, deleted and added games in RomM's name order, a new system, the full listings, Forget
check romm-incremental kiwami/tests/romm-incremental.sh

# Sync now in banana-sync finding the card's ROMs under another name by their contents (sizes, then MD5s, read once):
# the alias, its save in the game's slot, the ambiguous cases left alone, the sync before it by its remembered id
check romm-hash kiwami/tests/romm-hash.sh

# Home server > BIOS in banana-ui's Settings, headless, when banana-ui is built: the row (a paired RomM's), the list,
# ticks, the download asked for, RomM's errors, Wi-Fi off, touch
ui romm-bios-ui

# Tailscale in banana-ui's Settings, headless, when banana-ui is built (CI builds it before)
ui tailscale-ui

# the RetroAchievements group in Settings and the grid scrolling to it, headless, when banana-ui is built
ui ra-ui

# the check of RetroArch's GLSL shaders (kiwami/tests/glsl-precision.py), each .glsl's two stages as RetroArch compiles
# them on GLES 3, on made-up shaders: a macro defined twice, uniforms at two precisions (GLSL ES 1.00 and 3.00, declared
# or by default), the version mapping, known faults excused and gone. Then libretro's shaders at upstream's pin through
# upstream's install outside Buildroot (kiwami/tests/glsl-shaders.sh): failing the check alone, passing it with the
# fork's hook (kiwami/glsl-shaders.mk), libretro's but the vertex stages it raised, and its stops
if command -v glslangValidator >/dev/null; then
    check glsl-shaders 'kiwami/tests/glsl-shaders.sh "$BR"'
    check glsl-precision 'python3 -I kiwami/tests/glsl-precision.py --self-test'
else
    check glsl-precision "echo 'glsl-precision: skipped, no glslangValidator (glslang-tools)'"
fi

# the unit tests: banana-ui's code of the fork's that needs no screen, the status bar's backend, the game panel's status
# strip, Power scaling's governor, and the Game Boy Pokémon and Aria of Sorrow companions'
for u in gbpk aria main statusbar panelstatus clocks; do check "units $u" "kiwami/tests/units.sh $u"; done

# a board with KIWAMI_SERIAL=1, without per-package directories, as upstream's
check "board --serial" 'kiwami/tests/board-config.sh "$BR" --serial'

# Show sync times in banana-ui's Settings, headless, when banana-ui is built: the line under Sync now's bar and the row
ui sync-times-ui

# Home server > Installs from RomM in banana-ui's Settings, headless, when banana-ui is built: the row (a paired RomM
# 5.4's), its setting and banana-sync's kiwami installs on|off, a refused On put back, a failed Off kept, Wi-Fi off
ui romm-installs-ui

# Tailscale's icon in the status bar, headless on the real engine, when banana-ui is built: off and on, the shift, room
# before the date, the rest of both screens unchanged, the other themes
ui tailscale-icon-ui

# the fork's cores in Settings > Other systems, headless, when banana-ui is built
ui cores-ui

# Power scaling's row in Settings > Other systems, headless, when banana-ui is built: after Frontend, Off, A writes it
ui power-scaling-ui

# Status on the game panel in banana-ui, headless, when banana-ui is built: its Second screen row, the strip on the
# tiles view (the minute, the battery and network read every 10 s, the most crowded strip, Light, six tiles), and the
# keyboard and the companion's pages as with it off
ui panel-status-ui

# RetroArch's master behind the fork's pin: the guard on copies of upstream's RetroArch, each move caught
check retroarch-pin 'kiwami/tests/retroarch-pin.sh --self-test'

# the top Makefile's board build (kiwami/build.sh) in each mode, against made-up outputs
check build-mode kiwami/tests/build-mode.sh

# post-build.sh on made-up target folders: the share script's vetoes, SFTP's hidden files, the systems list left alone,
# PokeDaisy's credit, over-the-air updates off
check post-build-test kiwami/tests/post-build-test.sh

# the Game Boy Pokémon companion's committed data, and PokeDaisy's reference data
check gbpk-data kiwami/tests/gbpk-data.sh

# upstream's definition of Castlevania: Aria of Sorrow as the fork corrects it (docs/FORK.md, Upstream's files changed
# without a hook): this game's souls, bosses and ending, and their Spanish
check aria-definition 'python3 -I kiwami/tests/aria-definition.py'

# the Aria of Sorrow companion's rules file was made by the committed tool, ROM reader and corrections (the ROM isn't
# needed to tell), under 64 KB
check aria-rules 'kiwami/tools/aria-rules.sh --check'

# the comparison of two builds' images (kiwami/tests/image-compare.sh), its rules on made-up data: each kind of noise
# excused, each planted difference reported
check image-compare 'python3 -I kiwami/tests/image-compare.py --self-test'

# the audit of the libraries packages link against what they declare (kiwami/tests/deps-audit.py), on a made-up output
# built with the host's cc: an undeclared library reported, a declared, virtual or allowed one not, lists read right
if command -v cc >/dev/null && command -v readelf >/dev/null; then
    check deps-audit 'python3 -I kiwami/tests/deps-audit.py --self-test'
else
    check deps-audit "echo 'deps-audit: skipped, no cc or readelf'"
fi

# the fork's cores' RetroArch overrides, in a made-up config folder, and run-retroarch's hook
check core-overrides kiwami/tests/core-overrides.sh

# the fork's cores in ra-coreopts (SameBoy's palette and colour correction), through a copy on a made-up card, and its hook
check coreopts kiwami/tests/coreopts.sh

# RetroArch master's credentials file folded back into retroarch.cfg, on a made-up card, and ra-secrets' hook
check ra-keychain kiwami/tests/ra-keychain.sh

# Power scaling's launch script, sourced with a made-up settings.conf and devfreq (off, on, N64, no GPU), and
# run-retroarch's hook
check clocks kiwami/tests/clocks.sh

# the fork's shell scripts parse, the vendored C libraries are unchanged, the stand-in RetroAchievements server compiles
check sources kiwami/tests/sources.sh

# upstream's stand-in RomM on a port of its own (kiwami/tests/fake-romm-port.py), as the sync tests start it: eight
# at once
check fake-romm-port 'python3 -I kiwami/tests/fake-romm-port.py --self-test'

# when the identity check is skipped: what changes its key, and its record gone after a failure
check ui-objects-record kiwami/tests/ui-objects-record.sh

# the runner of these checks: the verdict, the number at once, each check's folder, an interrupted run
check run-checks-test kiwami/tests/run-checks-test.sh
}

# (the list whole before anything runs: made in a pipe, one cut short by an error would pass. exec: a signal for ci.sh
# is then the runner's, which stops its checks)
LIST=$(list)
exec kiwami/tests/run-checks.sh ${JOBS:+-j "$JOBS"} $VERBOSE <<EOF
$LIST
EOF
