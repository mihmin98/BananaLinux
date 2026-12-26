#!/bin/sh
# The fork's unit tests, built with the host's compilers and run. Run by kiwami/tests/ci.sh, each named one as a check
# of its own, or by hand:
#   kiwami/tests/units.sh [main|statusbar|panelstatus|clocks|gbpk|aria]...     all of them when none is named
set -e
cd "$(dirname "$0")/../.."
for u; do
    case $u in
    main|statusbar|panelstatus|clocks|gbpk|aria) ;;
    *) echo "usage: $0 [main|statusbar|panelstatus|clocks|gbpk|aria]..." >&2; exit 2 ;;
    esac
done
[ $# != 0 ] || set -- main statusbar panelstatus clocks gbpk aria
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
# the vendored C the tests link, built by banana-ui's own rules (nothing to do when it is up to date)
make -s -C ui kiwami-c

# banana-ui's code of the fork's that needs no screen (the JSON reader, Tailscale's status, the name, the QR code,
# Settings' grid of groups, RetroAchievements' replies, its account on the card and its games' hashes), with the
# host's g++ and the vendored C built by banana-ui's own rules (rcheevos' upstream's, in ui/rc-obj/<CC>/)
units_main() {
    ${CXX:-g++} -std=c++17 -Wall -Werror -I ui/src -o "$T/units" kiwami/tests/units.cpp ui/src/kiwami/json.cpp ui/src/kiwami/tsstatus.cpp \
        ui/src/qr/qrcodegen.cpp ui/src/kiwami/grid.cpp ui/src/kiwami/raclient.cpp ui/src/kiwami/rastore.cpp ui/src/kiwami/rahash.cpp \
        ui/src/kiwami/ra7z.cpp ui/src/kiwami/rachd.cpp ui/src/zip.cpp ui/src/zipdir.cpp \
        $(find ui/src/kiwami/third_party -name '*.kiwami.o') "ui/rc-obj/$(basename "${CC:-cc}")"/*.o "ui/rc-obj/$(basename "${CC:-cc}")"/rhash/*.o \
        -ldl -lz
    "$T/units" kiwami/tests/tailscale kiwami/tests/ra
}

# the status bar's backend (Tailscale's icon after the Wi-Fi icon) against a recording one, frames drawn as the
# engine's drawStatus draws them, and its interface check on lo
units_statusbar() {
    ${CXX:-g++} -std=c++17 -Wall -Werror -I ui/src -o "$T/statusbar-units" kiwami/tests/statusbar-units.cpp \
        ui/src/kiwami/statusbar.cpp
    "$T/statusbar-units"
}

# the game panel's status strip's state (the time, the battery and network read every 10 s and after a sleep, the
# time played, the log's lines) with stand-in sources, in UTC
units_panelstatus() {
    ${CXX:-g++} -std=c++17 -Wall -Werror -I ui/src -o "$T/panelstatus-units" kiwami/tests/panelstatus-units.cpp \
        ui/src/kiwami/panelstatus.cpp
    TZ=UTC "$T/panelstatus-units"
}

# Power scaling's governor for RetroArch: its patch (the governor's files alone) applied to an empty folder, the
# governor built with RetroArch's C89 flags (its Makefile's C89_BUILD lane, and the -D_GNU_SOURCE it builds every file
# with) at Buildroot's -O2 -D_FORTIFY_SOURCE=1 (whose snprintf checks warn of a path that may not fit), and run against
# made-up cpufreq and devfreq folders fed made-up frames
units_clocks() {
    mkdir "$T/ra"
    patch -s -p1 -d "$T/ra" < kiwami/patches/retroarch/0101-gfx-drm-kiwami-clocks-a-frame-driven-clock-governor.patch
    ${CC:-cc} -O2 -D_FORTIFY_SOURCE=1 -std=c89 -ansi -pedantic -Werror=pedantic -Wno-long-long \
        -Werror=declaration-after-statement -Wall -Werror -D_GNU_SOURCE -c -o "$T/kiwami_clocks.o" \
        "$T/ra/gfx/drivers_context/kiwami_clocks.c"
    ${CC:-cc} -std=c99 -Wall -Werror -D_GNU_SOURCE -I "$T/ra/gfx/drivers_context" -o "$T/clocks-units" \
        kiwami/tests/clocks-units.c "$T/kiwami_clocks.o"
    "$T/clocks-units"
}

# the Game Boy Pokémon companion's (ui/src/kiwami/gbpk/, GPL-3.0: kiwami/GB-POKEMON.md), its own binary: which game a
# ROM is (the made-up ones in kiwami/tests/gbpk/made-up/, plain and in archives), its data files and the list of ROMs
# its ROM tests expect (kiwami/tests/gbpk/roms.sha1), its text, its ROM reader on a made-up ROM, its memory reader
# replayed over PokeDaisy's captures (kiwami/tests/gbpk/fixtures/), Gen I's and II's rules through upstream's logic
# and its hooks, and the guides through upstream's loader. Its sources but the game panel's (game.cpp, host.cpp,
# panel.cpp: Settings' and the pages', built only into banana-ui, gbpk-ui.sh's)
units_gbpk() {
    gbpk_data() { ls ui/src/kiwami/gbpk/*.cpp | grep -Ev '/(game|host|panel)\.cpp$'; }
    ${CXX:-g++} -std=c++17 -Wall -Werror -I ui/src -o "$T/gbpk-units" kiwami/tests/gbpk-units.cpp $(gbpk_data) \
        ui/src/kiwami/json.cpp ui/src/kiwami/ra7z.cpp ui/src/zip.cpp ui/src/zipdir.cpp ui/src/nds/nitro.cpp ui/src/nds/model.cpp \
        ui/src/nds/logic.cpp ui/src/nds/guide.cpp ui/src/json.cpp ui/src/pokemon.cpp ui/src/pokemap.cpp \
        $(find ui/src/kiwami/third_party/lzma -name '*.kiwami.o') -lz -lpthread
    "$T/gbpk-units" kiwami/rootfs/usr/share/banana/companions/gb-pokemon kiwami/tests/gbpk
}

# the Aria of Sorrow companion's tables, on a made-up ROM (kiwami/tests/aria/madeup.h), whole and damaged, and its reader
# and game state on a made-up memory (aria/ram.h) with two saves' progress: once built as banana-ui is and once with
# the sanitizers, side by side. ARIA_ROM=<the USA release> checks the real one too
aria_units() {
    out=$1; shift
    ${CXX:-g++} -std=c++17 -Wall -Werror "$@" -I ui/src -o "$T/$out" kiwami/tests/aria-units.cpp \
        ui/src/kiwami/aria/rom.cpp ui/src/kiwami/aria/romfile.cpp ui/src/kiwami/aria/reader.cpp ui/src/kiwami/aria/state.cpp ui/src/kiwami/aria/rules.cpp \
        ui/src/kiwami/ra7z.cpp ui/src/zip.cpp ui/src/zipdir.cpp ui/src/nds/nitro.cpp ui/src/pokemon.cpp ui/src/pokemap.cpp \
        $(find ui/src/kiwami/third_party/lzma -name '*.kiwami.o') -lz -lpthread || return 1
    "$T/$out" kiwami/tests/aria
}
units_aria() {
    aria_units aria-units-san -g -fsanitize=address,undefined -fno-sanitize-recover=undefined > "$T/aria-san.log" 2>&1 & san=$!
    aria_units aria-units
    wait "$san" || { cat "$T/aria-san.log" >&2; exit 1; }
}

for u; do units_$u; done
