#!/bin/sh
# The Castlevania: Aria of Sorrow companion in banana-ui, headless at both panel sizes (ui/src/kiwami/aria/), on a
# made-up ROM and copies of a made-up game's memory (aria/fixture.cpp writes them; nothing of the game is here):
# - its two rows in Settings > Other systems > Second screen, after the Game Boy companion's: Off and Hidden on a fresh
#   card, A writing kiwami_aria_companion = on and kiwami_aria_spoilers = all;
# - with the row off nothing is opened; on, its pages take the panel once the ROM's SHA-1 matched, whether upstream's game
#   companion has the game too or not, and until then, or with a ROM of the same header and another SHA-1, the panel
#   stays as it was with nothing asked of the game;
# - the corner, the Companion button (Back) and F switching to the menu and back; the menu, not the game companion's
#   pages, behind it;
# - Map: its cells' colours, a room picked, near and dragged to the castle's edges, an area lit, a breakable wall, the
#   realm, what Show everything adds;
# - a room looked into: its walls, ledges and water, the player, its items and exits, the widest and the tallest, one not
#   visited;
# - waiting for a save, then Gear: its values, the most of everything, the longest names, scrolled to the end; Dark,
#   Light and Glass; the same memory again draws nothing;
# - Now, Souls, Enemies and Progress: their rows, order, odds and counts with spoilers hidden and with Show everything, and
#   a boss's fight taking the page and giving it back, the enemies' memory asked for only then;
# - Julius' pages, without a soul or an item, and Boss Rush's, one after another with the castle's and the title.
# - with GBA DS on the Game Boy Advance list, the game starts in RetroArch while the row is on.
# Needs ui/banana-ui (make ui), a C++ compiler and ImageMagick (the shots). Run by kiwami/tests/ci.sh when banana-ui is
# built, or by hand:
#   kiwami/tests/aria-ui.sh       (the shots and logs in $OUT, /tmp/kiwami-aria-ui by default)
set -e
cd "$(dirname "$0")/../.."
UI=$PWD/ui
OUT=${OUT:-${TMPDIR:-/tmp}/kiwami-aria-ui}
GAME=$OUT/game
ROM=$GAME/rom.gba
rm -rf "$OUT"; mkdir -p "$GAME"
${CXX:-g++} -std=c++17 -O1 -I ui/src -o "$OUT/fixture" kiwami/tests/aria/fixture.cpp ui/src/kiwami/aria/rom.cpp ui/src/nds/nitro.cpp
"$OUT/fixture" "$GAME" kiwami/tests/aria
KIWAMI_ARIA_SHA1=$(cat "$GAME/sha1")
export KIWAMI_ARIA_SHA1 KIWAMI_ARIA_DIR="$GAME" BANANA_THEMES="$PWD/system/rootfs/usr/share/banana/themes"

# run <name> <settings> <script>: one run of banana-ui on a fresh card with these lines in settings.conf (@C), its texts
# drawn on the companion's pages in the log; @ROM the made-up ROM
run() {
    name=$1 log=$OUT/$size-$1.log card=$OUT/card-$size-$1 CONF=$OUT/card-$size-$1/data/settings.conf
    "$UI/tests/fixture.sh" "$card" >/dev/null 2>&1
    printf 'wifi = on\n%b\n' "$2" > "$CONF"
    KIWAMI_ARIA_TRACE=1 "$UI/banana-ui" --headless "$OUT/$size-$name-" --size $size --assets "$UI/assets/rnds" \
        --banana "$UI/assets/banana" --systems "$PWD/system/rootfs/etc/banana/systems.conf" --roms "$card/roms" --data "$card/data" \
        --script "$(echo "$3" | sed "s|@ROM|$ROM|g; s|@C|$CONF|g; s|@G|$GAME|g")" 2> "$log" ||
        bad "banana-ui exited $?: $(tail -n 2 "$log")"
}
# with GBA DS's line on the Game Boy Advance list, the line a game starts with (upstream's run.sh has its own companions'):
# the list's own while the row is on, as GBA DS's gets no game panel; GBA DS's for another game, with the row off, and
# when it is the choice on the game's page
gbads() {
    size=any name=gbads dir=$OUT/gbads
    mkdir -p "$dir/data" "$dir/roms/gba"
    : > "$dir/launch.sh"
    theirs="bash '$dir/banana-play.sh' %ROM%"
    sed "/^\[gba\]/,/^\[/s#^run = .*#run = $theirs#" system/rootfs/etc/banana/systems.conf > "$dir/systems.conf"
    printf '[gba]\n# gba-ds: run = own-line %%ROM%%\nrun = %s\n' "$theirs" > "$dir/data/systems.conf"
    cp "$ROM" "$dir/roms/gba/Aria.gba"
    head -c 512 /dev/zero > "$dir/roms/gba/Other.gba"
    line on Aria "own-line %ROM%"
    line off Aria "$theirs"
    line on Other "$theirs"
    echo "Aria.gba = gbads" > "$dir/data/gba-per-game.conf"
    line on Aria "banana-perf performance >/dev/null 2>&1; exec bash '$dir/launch.sh' %ROM%"
}
# line <the row> <game> <line>
line() {
    echo "kiwami_aria_companion = $1" > "$dir/data/settings.conf"
    got=$("$UI/banana-ui" --headless "$dir/" --size 640x480 --assets "$UI/assets/rnds" --systems "$dir/systems.conf" --roms "$dir/roms" \
        --data "$dir/data" --script "gbarun $dir/roms/gba/$2.gba" 2>&1 | sed -n "s#^.*gbarun $dir/roms/gba/$2.gba: ##p")
    [ "$got" = "$3" ] || bad "$2 with the row $1 starts with '$got', not '$3'"
}
bad() { echo "FAIL $size $name: $*"; echo "$name" >> "$OUT/$size.failed"; }
logged() { grep -qE -- "$1" "$log" || bad "no '$1' in the log: $(grep -E 'aria(panel|host|feed)|gtouch' "$log" | tail -n 3 | tr '\n' ' ')"; }
never() { ! grep -qE -- "$1" "$log" || bad "'$1' in the log"; }
# the texts drawn in the page's last frame before the shot $1 (one a line), and whether $2 is one of them
texts() { sed "/gshot $1\$/q" "$log" | awk '/aria text: ----$/ { t = "" ; next } /aria text: / { sub(/.*aria text: /, ""); t = t $0 "\n" } END { printf "%s", t }'; }
says() { texts "$1" | grep -qxF -- "$2" || bad "$1 doesn't say '$2': $(texts "$1" | tr '\n' '|')"; }
silent() { ! texts "$1" | grep -qE -- "$2" || bad "$1 says '$2'"; }
shown() {
    f=$OUT/$size-$name-$1-bot.png
    [ -s "$f" ] && [ "$(convert "$f" -format '%[fx:standard_deviation>0.01]' info: 2>/dev/null)" = 1 ] || bad "$f missing or blank"
}
differ() { ! cmp -s "$OUT/$size-$name-$1-bot.png" "$OUT/$size-$name-$2-bot.png" || bad "$1 and $2 are the same"; }
same() { cmp -s "$OUT/$size-$name-$1-bot.png" "$OUT/$size-$name-$2-bot.png" || bad "$1 and $2 aren't the same"; }

# the colour of a px of a shot (640x480's), and whether it is this one
at() { convert "$OUT/$size-$name-$1-bot.png" -format "%[hex:p{$(awk -v k="$k" -v x="$2" -v y="$3" 'BEGIN { printf "%d,%d", x * k, y * k }')}]" info: 2>/dev/null | cut -c1-6 | tr A-F a-f; }
is() { c=$(at "$1" "$2" "$3"); [ "$c" = "$4" ] || bad "$1 at $2,$3 is $c, not $4${5:+ ($5)}"; }
# a cell of the castle map (whole, and near with the view's corner at $4,$5 px): a point in its lower right, off the marks
cell() { is "$1" "$(awk -v c="$2" 'BEGIN { print 21 + 8 * c + 7.2 }')" "$(awk -v c="$3" 'BEGIN { print 87 + 8 * c + 7.2 }')" "$4" "cell $2,$3"; }
near() { is "$1" "$(awk -v c="$2" -v o="$4" 'BEGIN { print 20 - o + 16 * c + 14.4 }')" "$(awk -v c="$3" -v o="$5" 'BEGIN { print 66 - o + 16 * c + 14.4 }')" "$6" "near, cell $2,$3"; }
# a tap on one of the tabs
tab() {
    set -- "$1" Map Now Souls Enemies Gear Progress
    n=$(($# - 1)) i=0 t=$1
    while [ "$2" != "$t" ]; do shift; i=$((i + 1)); done
    echo "gtouch $((18 + (604 * (2 * i + 1)) / (2 * n))) 448"
}

ON='kiwami_aria_companion = on'
GEAR="gshot tabs; $(tab Gear)"		# (a frame first: a tap is on what was drawn)
OPEN="home 0; ariapanel 1 @C @ROM; ariahost"

checks() {
    # the rows: Settings open on Other systems' Second screen row, A its page; Down eight and nine more are the two
    run rows "" "home 0; wait 2400; press start; row Other systems ra_second; press a; press down; press down; press down; \
press down; press down; press down; press down; press down; wait 1; shot off; press a; wait 1; shot on; press down; wait 1; shot hidden; press a; wait 1; shot all"
    logged "kiwami: rows in Second screen: kiwami_pokemon_companion_gb kiwami_pokemon_companion_gbc kiwami_aria_companion kiwami_aria_spoilers kiwami_panel_status$"
    grep -qx 'kiwami_aria_companion *= *"*on"*' "$CONF" || bad "no kiwami_aria_companion = on: $(grep aria "$CONF")"
    grep -qx 'kiwami_aria_spoilers *= *"*all"*' "$CONF" || bad "no kiwami_aria_spoilers = all: $(grep aria "$CONF")"
    [ "$(grep -c kiwami_ "$CONF")" = 2 ] || bad "more than the two rows written: $(grep kiwami_ "$CONF" | tr '\n' ' ')"
    shown off; differ off on; differ hidden all

    # the row off, or not in the file: nothing opened, nothing asked
    for v in "" "kiwami_aria_companion = off"; do
        run off "$v" "$OPEN; ariafeed @G/gear.ram; gtouch 570 28"
        logged "ariapanel: companion none$"
        logged "ariafeed gear.ram: asked 0, .* view $"
        never "aria companion:"
    done

    # on: the pages once the ROM is confirmed; waiting for a save; the castle; the same again draws nothing; a changed
    # number does; the title screen again leaves nothing of the game
    run gear "$ON" "$OPEN; gshot wait; ariafeed @G/title.ram; gshot title; wait 300; ariafeed @G/gear.ram; $GEAR; gshot gear; \
wait 300; ariafeed @G/gear.ram; gshot again; wait 300; ariafeed @G/hurt.ram; gshot hurt; wait 300; ariafeed @G/moved.ram; wait 300; ariafeed @G/moved.ram; \
wait 300; ariafeed @G/full.ram; gshot full; gtouch 474 85; gshot armor; gtouch 572 85; gshot items; wait 300; ariafeed @G/new.ram; gshot new; \
wait 300; ariafeed @G/title.ram; gshot left"
    logged "aria companion: Castlevania: Aria of Sorrow$"
    logged "aria companion: confirmed$"
    logged "ariahost: 1 view pages:Waiting$"
    logged "ariafeed title.ram: asked [1-9][0-9]*, nothing new, view pages:Waiting$"
    logged "ariafeed gear.ram: asked [1-9][0-9]*, drawn, view pages:Map$"
    logged "ariafeed gear.ram: asked [1-9][0-9]*, nothing new, view pages:Gear$"
    logged "ariafeed hurt.ram: asked [1-9][0-9]*, drawn, view pages:Gear$"
    logged "ariafeed moved.ram: asked [1-9][0-9]*, nothing new, view pages:Gear$"		# (another cell: nothing of it on Gear)
    logged "ariafeed new.ram: asked [1-9][0-9]*, drawn, view pages:Gear$"
    logged "aria companion: room 0/0: 1 items, 1 souls, 0 bosses within reach$"
    says wait "Waiting for your save"; same wait title
    says gear "Level 34, 14 520 gold"; says gear "210 / 480"; says gear "90 / 200"; says gear "8 380 left"
    for t in 77 41 31 32 33 34 "Weapon Seventeen!" "Armor 3" "Armor 40" "Bullet 2" "Guardian 2" "Enchanted 0" "Weapons 3" "Items 2" \
        "worn, +68 ATK" "Weapon 5 x2" "+15 ATK"; do says gear "$t"; done
    same gear again; differ gear hurt; says hurt "60 / 480"
    says full "Level 99, 9 999 999 gold"; says full "9 999 / 9 999"; says full "Weapons 59"; says full "Weapon Seventeen! x9"
    says armor "Armor 3 x9"; says armor "worn, +4 DEF, +1 STR"; says items "Item 0"; says items "x9"
    says new "Level 1, 0 gold"; says new "None yet"; says new "Nothing"; silent new "Seventeen"
    same left title
    for i in wait gear full armor items new; do shown $i; done

    # Map, the first page: a save room, the player's room, the cells been in and not; the room picked and none by a tap
    # away from the castle; an area lit and put out; another cell draws it anew, the same memory doesn't
    seen=46608f lit=6d8cc4 save=c8504a
    run map "$ON" "$OPEN; ariafeed @G/castle.ram; gshot map; wait 300; ariafeed @G/castle.ram; wait 300; ariafeed @G/walk.ram; gshot walk; \
gtouch 66 249; gshot pick; gtouch 300 120; gshot none; gtouch 530 235; gshot area; wait 300; ariafeed @G/broken.ram; gshot broken; \
wait 300; ariafeed @G/picked.ram; gshot picked; wait 300; ariafeed @G/tall.ram; gshot tall"
    logged "ariafeed castle.ram: asked [1-9][0-9]*, drawn, view pages:Map$"
    logged "ariafeed castle.ram: asked [1-9][0-9]*, nothing new, view pages:Map$"
    logged "ariafeed walk.ram: asked [1-9][0-9]*, drawn, view pages:Map$"
    says map "Castle Corridor"; says map "Castle 0.9%, items 0 of 24, souls 0 of 120"; says map "You are here"; says map "Room 0, visited"; says map "Weapon"
    says map "To get now"; says map "2"; silent map "Can get now|Not yet|Weapon 5"
    cell map 2 20 $save; cell map 3 20 $save; cell map 4 20 d8a838; cell map 5 20 $seen; cell map 6 20 $seen; cell map 9 20 $seen
    cell map 10 20 "$(at map 300 120)"; cell map 2 18 "$(at map 300 120)"; cell map 48 5 "$(at map 300 120)"
    is map 41 251 f6f3ff "the player"; is walk 49 251 f6f3ff "the player a cell on"; is walk 41 251 $save
    says pick "Room picked"; says pick "Chapel"; says none "You are here"; same walk none
    differ none area; cell area 7 20 $lit
    is map 69.6 251 "$(at map 300 120)" "the wall"; is broken 69.6 251 $lit "the wall broken"
    says picked "Nothing left here"; says picked "Castle 0.9%, items 1 of 24, souls 0 of 120"
    says tall "Dance Hall"; cell tall 48 2 $lit; cell tall 48 17 $lit; is tall 409 179 f6f3ff "the player"

    # near: twice as large, on the player or the room picked, dragged no further than the castle's edges; kept on another
    # page; the player followed until it is dragged
    run near "$ON" "$OPEN; ariafeed @G/castle.ram; gshot whole; gtouch 447 28; gshot near; $GEAR; gshot gear; $(tab Map); gshot kept; gtouch 110 390; gshot off; gtouch 108 225; gshot room; gtouch 447 28; gshot pick; \
$(drag 400 300 300 200); gshot drag; $(drags 500 380 60 90 4); gshot corner; $(drag 500 380 60 90); gshot last; wait 300; ariafeed @G/walk.ram; gshot still; gtouch 447 28; gshot back; \
gtouch 447 28; gshot picked; gtouch 447 28; gshot whole2; gtouch 300 120; wait 300; ariafeed @G/tall.ram; gtouch 447 28; gshot tall"
    near near 2 20 0 167 $save; near near 5 20 0 167 $seen; differ near gear; same near kept
    same off kept; says off "Tap a room to look inside"; says room "Chapel, room 0"; says room "Visited, nothing left"
    says pick "Chapel, room 0"; says pick "Zoom out"; near drag 7 20 100 238 $seen; near drag 9 20 100 238 $seen
    differ near drag; same corner last; same corner still
    says back "Room picked"; differ picked near
    near tall 48 5 200 23 $lit; near tall 48 17 200 23 $lit
    # Show everything: the rooms not visited, what there is to get, the walls to break
    run all "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/castle.ram; gshot map; gtouch 410 150; gshot pick; wait 300; ariafeed @G/broken.ram; gshot broken"
    says map "Can get now"; says map "Not yet"; says map "Weapon 5"
    cell map 12 20 34323e; cell map 2 18 34323e; cell map 48 5 34323e; cell map 5 20 $seen
    says pick "Dance Hall"; says pick "Room 0, not visited"; says pick "Item 3"
    is map 69.6 251 f8c030 "the wall"; is broken 69.6 251 $seen "the wall broken"
    # the realm: its current room alone, with no castle and no zoom
    run realm "$ON" "$OPEN; ariafeed @G/realm.ram; gshot map"
    says map "Chaotic Realm"; says map "You are here"; silent map "Zoom|Save"; is map 170 200 $lit; is map 250 230 $lit; is map 80 250 "$(at map 60 100)"
    run saves "$ON" "$OPEN; ariafeed @G/49.ram; gshot half; wait 300; ariafeed @G/99.ram; gshot most"
    says half "Castle 49.1%, items 10 of 25, souls 28 of 120"; says most "Castle 99.2%, items 20 of 24, souls 99 of 120"

    # inside a room: the one the player is in, its item, gone once taken, and the way back; one packed in the ROM, with a
    # ledge, water and a slope; the widest and the tallest a room can be
    run room "$ON" "$OPEN; ariafeed @G/castle.ram; gshot map; gtouch 530 162; gshot here; wait 300; ariafeed @G/castle.ram; wait 300; ariafeed @G/step.ram; gshot step; \
wait 300; ariafeed @G/picked.ram; gshot picked; gtouch 447 28; gshot back; gtouch 59 251; gshot pick; gtouch 530 162; gshot packed; $(tab Map); gshot tab; \
gtouch 80 251; gshot pick2; gtouch 530 162; gshot wide; gtouch 447 28; wait 300; ariafeed @G/tall.ram; gshot map2; gtouch 409 160; gshot pick3; gtouch 530 162; gshot tall"
    logged "ariafeed castle.ram: asked [1-9][0-9]*, nothing new, view pages:Room$"
    logged "ariafeed step.ram: asked [1-9][0-9]*, drawn, view pages:Room$"
    says here "Castle Corridor, room 0"; says here "You are here, 1 item left"; says here "Weapon"; says here "You can get it now"; says here "Exits: Castle Corridor (up, not visited), Castle Corridor (right)"
    says picked "You are here, nothing left"; silent picked "Weapon|get it now$"; differ here step; says back "Look inside"
    says packed "Castle Corridor, room 2"; says packed "Visited, 1 item left"; says packed "Exits: Castle Corridor (left), Chapel (right)"; says tab "Look inside"
    is packed 188 340 $seen "solid"; is packed 451 309 2a4063 "water"; is packed 430 199.7 9a94a8 "a ledge"; is packed 330 150 0d0c11 "air"
    says wide "Study, room 0"; says wide "Visited, 5 items left"; is wide 450 179 $seen "solid"; is wide 450 192 0d0c11 "air"; is wide 40 205.4 $seen "its first screen"; is wide 600 179 $seen "its last"
    says tall "Dance Hall, room 0"; says tall "You are here, 1 item left"; is tall 320 73 $seen "solid"; is tall 320 345 $seen "its last screen"; is tall 320 120 0d0c11 "air"
    # not visited: closed when another save hasn't been there while spoilers are hidden, and no longer picked, as if it had
    # never been; open with Show everything
    run shut "$ON" "$OPEN; ariafeed @G/gear.ram; gshot fresh; wait 300; ariafeed @G/castle.ram; gshot map; gtouch 66 249; gshot pick; gtouch 530 162; gshot open; wait 300; ariafeed @G/gear.ram; gshot shut; gtouch 530 162; gshot here"
    says pick "Room picked"; says open "Chapel, room 0"; says shut "You are here"; silent shut "Room picked|not visited"; same fresh shut; says here "Castle Corridor, room 0"
    logged "ariafeed gear.ram: asked [1-9][0-9]*, drawn, view pages:Map$"
    run open "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/castle.ram; gshot map; gtouch 410 150; gshot pick; gtouch 530 162; gshot room"
    says room "Dance Hall, room 0"; says room "Not visited, 1 item left"; says room "Item 3"; says room "Not within reach yet"
    run realmroom "$ON" "$OPEN; ariafeed @G/realm.ram; gshot map; gtouch 530 162; gshot room"
    says room "Chaotic Realm, room 0"; says room "Armor"
    # (looked inside with the map near: back in the castle the realm's room isn't picked on it, whatever is shown)
    for v in hidden all; do
        run realmback "$ON\nkiwami_aria_spoilers = $v" "$OPEN; ariafeed @G/castle.ram; gshot map; gtouch 447 28; gshot near; wait 300; ariafeed @G/realm.ram; gshot realm; gtouch 530 162; gshot room; gtouch 447 28; gshot back; \
wait 300; ariafeed @G/castle.ram; gshot castle; gtouch 447 28; gshot whole"
        says room "Chaotic Realm, room 0"; silent castle "Chaotic Realm"; same near castle; same map whole
    done
    # (nor does it stay open; in the realm, whose rooms the game's map doesn't know, one left isn't said to be not visited)
    run realmopen "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/castle.ram; gshot map; wait 300; ariafeed @G/realm.ram; gshot realm; gtouch 530 162; gshot room; wait 300; ariafeed @G/realm-next.ram; gshot next; \
wait 300; ariafeed @G/castle.ram; gshot castle"
    says next "Chaotic Realm, room 0"; says next "1 item left"; silent next "isited"; same map castle
    # nothing of another save stays on the map: not the area lit, which goes out in the same one too once nothing is left
    # in it, nor the place it was dragged to
    run others "$ON" "$OPEN; ariafeed @G/julius.ram; gshot julius; wait 300; ariafeed @G/everything.ram; gshot none; wait 300; ariafeed @G/new.ram; gshot new; gtouch 447 28; gshot newnear; gtouch 447 28; \
wait 300; ariafeed @G/castle.ram; gshot castle; gtouch 530 234; gshot lit; wait 300; ariafeed @G/beaten.ram; gshot still; wait 300; ariafeed @G/everything.ram; gshot none2; \
wait 300; ariafeed @G/castle.ram; gshot again; gtouch 530 234; gshot lit2; wait 300; ariafeed @G/julius.ram; gshot julius2; \
wait 300; ariafeed @G/castle.ram; gshot again2; gtouch 530 234; gtouch 447 28; gshot near; $(drags 500 380 60 90 4); gshot corner; wait 300; ariafeed @G/new.ram; gshot newnear2; gtouch 447 28; gshot new2"
    differ castle lit; cell lit 7 20 $lit; cell still 7 20 $lit; same none none2; same castle again; same julius julius2; differ near corner; same newnear newnear2; same new new2

    # Now: the boss that can be reached, what lies in the castle by kind, the souls by their odds; what lies past a boss
    # only once it is beaten, and no more line for it; one area from the map's list and back; an item's area on the map
    NOW="gshot tabs; $(tab Now)"
    run now "$ON" "$OPEN; ariafeed @G/castle.ram; $NOW; gshot now; wait 300; ariafeed @G/castle.ram; wait 300; ariafeed @G/walk.ram; wait 300; ariafeed @G/souls.ram; gshot souls; \
wait 300; ariafeed @G/beaten.ram; gshot beaten; $(drag 200 380 200 130); gshot more; wait 300; ariafeed @G/everything.ram; gshot empty; wait 300; ariafeed @G/castle.ram; gshot again; \
gtouch 200 170; gshot item; gtouch 530 235; gshot area; gtouch 447 28; gshot all"
    logged "ariafeed castle.ram: asked [1-9][0-9]*, nothing new, view pages:Now$"; logged "ariafeed walk.ram: asked [1-9][0-9]*, nothing new, view pages:Now$"
    drawn=$(texts now | tr '\n' '|')
    case $drawn in "What you can get now|4 items and 13 souls within reach|A boss to beat: ???|Dance Hall|In the castle|4|Soul|Study|Weapon|Castle Corridor|Weapon|Study|Gold|Study|Souls|13|1 in "*) ;; *) bad "the lists: $drawn";; esac
    drawn=$(texts souls | tr '\n' '|')
    case $drawn in *"|In the castle|6|equip Guardian 0|Ability soul|Study|Soul|Study|Weapon|Castle Corridor|Weapon|Study|equip Enchanted 0|Accessory|Study|Gold|Study|Souls|"*) ;; *) bad "with what to equip: $drawn";; esac
    says beaten "19 items and 14 souls within reach"; silent beaten "boss|Dance Hall, "; differ beaten more
    says empty "0 items and 0 souls within reach"; says empty "Nothing for now: go on with the story, or look"; says empty "None missing from the enemies"; same again now
    logged "gtouch 200 170: action 0 keys 0 view pages:Map$"; says item "You are here"; cell item 7 20 $lit; cell item 5 20 $seen
    says area "Study"; says area "3 items and 12 souls within reach"; silent area "Castle Corridor"; same all now
    # (hidden: no name of anything not found, in any frame of all of these)
    never "aria text: (Weapon|Item|Armor|Bullet|Ability) [0-9]"; never "aria text: .*(Enemy [0-9]|room [0-9]|breakable)"
    run nowall "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/souls.ram; $NOW; gshot now; gtouch 200 170; gshot item; $NOW; gshot tabs2; gtouch 200 78; gshot boss; $NOW; gshot tabs3; gtouch 480 170; gshot soul"
    drawn=$(texts now | tr '\n' '|')
    case $drawn in *"|A boss to beat: Enemy 33|Dance Hall, room 0|In the castle|6|equip Guardian 0|Ability 4|Study, room 0|Guardian 0|Study, room 0|Weapon 5|"*"|equip Enchanted 0|Armor 30|Study, room 0|500 gold|Study, room 0|Souls|13|1 in "*) ;; *) bad "with names: $drawn";; esac
    says now "Bullet 24"; says now "Enemy 24, Study"; says item "Room picked"; says item "Study"; says boss "Dance Hall"; says boss "Room 0, not visited"; says soul "Enemy 24"; says soul "Study"; says soul "Item 24"

    # Souls: each colour's count, a soul missing and not met, owned twice, lying in the castle; the odds of one with the
    # Soul Eater Ring worn and not, and for another; where it is on the map
    SOULS="gshot tabs; $(tab Souls)"
    run souls "$ON" "$OPEN; ariafeed @G/souls.ram; $SOULS; gshot first; wait 300; ariafeed @G/walk.ram; ariafeed @G/souls.ram; $(drags 110 390 110 134 3); \
gshot rows; wait 300; ariafeed @G/noring.ram; gshot noring; gtouch 85 75; gshot guardian; gtouch 326 382; gshot map; $SOULS; gshot back"
    says first "2 of 120"; says first "0/55"; says first "1/24"; says first "1/35"; says first "0/6"; says first "???"; says first "Not owned"; says first "What it does shows once its enemy was met."
    says noring "3 of 120"; says noring "1/55"; says noring "Bullet 24"; says noring "x2"; silent rows "Bullet [0-9]"
    says guardian "Guardian 0"; says guardian "Owned: 1"; says guardian "Study"; says guardian "It lay in the castle: no enemy leaves it."; says guardian "2 a second"; silent guardian "Chance|1 in"
    says map "Room picked"; says map "Study"; says back "Guardian 0"
    # a room never been in isn't given away: its enemy met elsewhere lights the area alone, or picks the room of its that
    # was visited; and the one open closes when a save of the other mode is loaded where it wasn't visited
    run unseen "$ON" "$OPEN; ariafeed @G/met.ram; $SOULS; gshot first; $(drags 110 390 110 134 3); gshot rows; gtouch 110 174; gshot soul; gtouch 326 382; gshot map; $SOULS; gshot back; gtouch 110 242; gshot other; gtouch 326 382; gshot visited; \
wait 300; ariafeed @G/noring.ram; $SOULS; gshot kinds; gtouch 85 75; gshot guardian; gtouch 326 382; gshot picked; gtouch 533 162; gshot open; wait 300; ariafeed @G/julius-new.ram; gshot julius"
    says soul "Bullet 24"; says soul "Study"; says map "You are here"; silent map "Room picked"
    says other "Bullet 26"; says visited "Room picked"; says visited "Dance Hall"; says visited "Room 0, visited"
    says picked "Study"; says picked "Room 0, visited"; says open "Study, room 0"; says julius "You are here"; silent julius "Exits|Room picked"
    # (a state where only the visited rooms are others draws nothing on Souls; the tap goes by what it says)
    run stale "$ON" "$OPEN; ariafeed @G/met-seen.ram; $SOULS; gshot first; $(drags 110 390 110 134 3); gshot rows; gtouch 110 174; gshot soul; wait 300; ariafeed @G/met.ram; gtouch 326 382; gshot unseen; \
$SOULS; gshot again; wait 300; ariafeed @G/met-seen.ram; gtouch 326 382; gshot seen"
    logged "ariafeed met.ram: asked [1-9][0-9]*, nothing new, view pages:Souls$"
    says soul "Bullet 24"; says unseen "You are here"; silent unseen "Room picked"; says seen "Study"; says seen "Room 0, visited"
    run soul "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/noring.ram; $SOULS; gshot first; $(drags 110 390 110 134 3); gshot rows; gtouch 110 174; gshot picked; wait 300; ariafeed @G/ring.ram; gshot ring; \
gtouch 135 75; gshot enchanted; gtouch 185 75; gshot abilities; gtouch 110 262; gshot ability"
    says first "Bullet 0"; says first "What Bullet 0 does, by pressing Down + Jump."; says first "Chance a kill"; # (its rate 8, Luck 34: 6 of 94, with the ring 14, a second one 3)
    drawn=$(texts first | tr '\n' '|'); case $drawn in *"|Now|1 in 16|Armor 40 worn|1 in 7|For a second one|1 in 31|"*) ;; *) bad "the odds: $drawn";; esac
    drawn=$(texts picked | tr '\n' '|'); case $drawn in *"|Bullet 24|Bullet|What Bullet 24 does"*"|From|Enemy 24|Where|Study|MP|29|Chance a kill|Another one, now|1 in 31|Armor 40 worn|1 in 9|Show on the map|"*) ;; *) bad "the soul picked: $drawn";; esac
    silent ring "Armor 40 worn"; says ring "Another one, now"; differ picked ring
    says enchanted "Enchanted 0"; says ability "Ability 4"; says ability "Not owned"; says ability "It lies in the castle: no enemy leaves it."; silent ability "MP"

    # a boss's fight takes the page, with its HP, and its end gives back the one before, unless another was picked; the
    # enemies are read from the game's memory only then, and while their page shows
    run fight "$ON" "$OPEN; ariafeed @G/castle.ram; $NOW; gshot now; wait 600; ariafeed @G/castle.ram; wait 600; ariafeed @G/fight.ram; gshot start; wait 600; ariafeed @G/fight.ram; gshot full; \
wait 600; ariafeed @G/fight.ram; wait 600; ariafeed @G/half.ram; gshot half; wait 600; ariafeed @G/low.ram; gshot low; wait 600; ariafeed @G/dead.ram; gshot dead; wait 600; ariafeed @G/picked.ram; gshot over; \
wait 600; ariafeed @G/picked.ram; wait 600; ariafeed @G/fight.ram; $GEAR; wait 600; ariafeed @G/half.ram; wait 600; ariafeed @G/castle.ram; wait 600; ariafeed @G/castle.ram; $(tab Enemies); wait 600; ariafeed @G/castle.ram"
    drawn=$(grep -o 'ariafeed .*' "$log" | sed 's/asked 7,/few,/; s/asked [0-9]*,/many,/; s/ariafeed //; s/view pages://' | tr '\n' ';')
    [ "$drawn" = "castle.ram: few, drawn, Map;castle.ram: few, nothing new, Now;fight.ram: few, drawn, Enemies;fight.ram: many, drawn, Enemies;fight.ram: many, nothing new, Enemies;\
half.ram: many, drawn, Enemies;low.ram: many, drawn, Enemies;dead.ram: many, drawn, Enemies;picked.ram: many, drawn, Now;picked.ram: few, nothing new, Now;fight.ram: few, drawn, Enemies;\
half.ram: many, nothing new, Gear;castle.ram: many, nothing new, Gear;castle.ram: few, nothing new, Gear;castle.ram: many, nothing new, Enemies;" ] || bad "the fight: $drawn"
    says start "A boss fight"; says full "Fighting Enemy 33"; says full "133 of 133 HP"; says half "60 of 133 HP"; says low "10 of 133 HP"; says dead "0 of 133 HP"; says over "What you can get now"
    is full 236 108 58d068 "full"; is half 236 108 f8c030 "less than half"; is low 236 108 f06858 "nearly none"; is dead 236 108 "$(at low 600 108)" "none"; is half 600 108 "$(at low 600 108)" "its lost part"
    # the bestiary: one not met, the one last hit, one picked, and from its soul to Souls and back
    ENEMIES="gshot tabs; $(tab Enemies)"
    run enemies "$ON" "$OPEN; ariafeed @G/souls.ram; $ENEMIES; gshot none; wait 600; ariafeed @G/foes.ram; wait 600; ariafeed @G/foes.ram; gshot foes; wait 600; ariafeed @G/hit.ram; gshot hit; gtouch 110 150; gshot picked; \
wait 600; ariafeed @G/foes.ram; wait 600; ariafeed @G/hit.ram; gshot kept; $ENEMIES; gshot again; gtouch 400 235; gshot soul"
    says none "0 of 113 enemies beaten"; says none "???"; says none "Not met yet: what it is shows once you have fought it."; silent none "Enemy [0-9]|HP|Slash"
    [ "$(texts hit | grep -c "^Enemy 25$")" = 2 ] || bad "the enemy hit is not in sight in the list"; says hit "50 of 125 HP"; says hit "Curse"; says hit "Stone"; says hit "Bullet 25, a soul"; says hit "not owned"; says hit "1 in 7"; says hit "Study"; says hit "No"; says picked "???"; same picked kept
    says again "50 of 125 HP"; says soul "Bullet 25"; says soul "Chance a kill"
    run bestiary "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/noring.ram; $SOULS; gshot first; $(drags 110 390 110 134 3); gshot rows; gtouch 110 174; gshot soul; gtouch 518 382; gshot enemy; $(drags 110 390 110 90 14); gshot last"
    drawn=$(texts enemy | tr '\n' '|')
    case $drawn in *"|Enemy 24|Attack 20, defense 5|124 HP|Weak to|Poison|Resists|Thunder|Leaves|"*"|1 in 31|Bullet 24, a soul|x2|1 in 38|Item 24|not had yet|1 in 134|Weapon 6|not had yet|Where|Study|Beaten before|No|"*) ;; *) bad "an enemy: $drawn";; esac
    says last "Longest Enemy Name"

    # Progress: the two saves' numbers, a hard game's items and a normal one's, the bosses beaten, within reach and not
    # met, more than 100% of the castle, and the ending told with Show everything alone
    PROGRESS="gshot tabs; $(tab Progress)"
    run progress "$ON" "$OPEN; ariafeed @G/castle.ram; $PROGRESS; gshot start; wait 300; ariafeed @G/walk.ram; wait 300; ariafeed @G/49.ram; gshot half; wait 300; ariafeed @G/99.ram; gshot most; wait 300; ariafeed @G/over.ram; gshot over; \
wait 300; ariafeed @G/beaten.ram; gshot beaten; gtouch 470 104; gshot boss"
    logged "ariafeed walk.ram: asked [1-9][0-9]*, nothing new, view pages:Progress$"
    drawn=$(texts start | tr '\n' '|')
    case $drawn in "Progress|Normal game|Castle|0.9%|Items|0 of 24|Souls|0 of 120|Enemies|0 of 113|Warp rooms|0 of 8|The ending|"*"|Books found: 0 of 3|Bosses|0 of 11|within reach|???, Dance Hall|???|"*) ;; *) bad "the start: $drawn";; esac
    drawn=$(texts half | tr '\n' '|')
    case $drawn in "Progress|Hard game|Castle|49.1%|Items|10 of 25|Souls|28 of 120|Enemies|0 of 113|Warp rooms|4 of 8|"*"|Bosses|5 of 11|beaten|Enemy 33|beaten|"*) ;; *) bad "the first save: $drawn";; esac
    drawn=$(texts most | tr '\n' '|')
    case $drawn in "Progress|Normal game|Castle|99.2%|Items|20 of 24|Souls|99 of 120|Enemies|0 of 113|Warp rooms|8 of 8|"*"|Bosses|10 of 11|"*) ;; *) bad "the second save: $drawn";; esac
    says over "104.1%"; says over "within reach"; is over 214 83 58d068 "its bar"; is over 222 83 "$(at start 222 83)" "past its bar"; is start 214 83 "$(at half 214 83)" "the bar's empty part"
    says beaten "1 of 11"; says beaten "Enemy 33"; says boss "Enemy 33"; says boss "133 HP"; says boss "Yes"
    never "aria text: .*(Bullet 43|Guardian 1|Enchanted 6|Graham)"
    run ending "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/49.ram; $PROGRESS; gshot half; wait 300; ariafeed @G/99.ram; gshot most; gtouch 100 288; gshot soul"
    drawn=$(texts half | tr '\n' '|'); case $drawn in *"|The ending|Bullet 43|not owned|Guardian 1|not owned|Enchanted 6|not owned|Have all three "*) ;; *) bad "the ending: $drawn";; esac
    drawn=$(texts most | tr '\n' '|'); case $drawn in *"|The ending|Bullet 43|owned|Guardian 1|owned|Enchanted 6|owned|Have all three "*) ;; *) bad "the ending, its souls owned: $drawn";; esac
    silent half "[?][?][?]"; says soul "Bullet 43"

    # from the castle to Julius, to Boss Rush, to the title and back: each has its own pages, from the next set on
    run modes "$ON" "$OPEN; ariafeed @G/castle.ram; $PROGRESS; wait 600; ariafeed @G/julius.ram; gshot julius; wait 600; ariafeed @G/rush.ram; gshot rush; wait 600; ariafeed @G/rush-fight.ram; wait 600; ariafeed @G/rush-fight.ram; gshot fight; \
wait 600; ariafeed @G/rush-fight.ram; wait 600; ariafeed @G/rush-later.ram; gshot later; wait 600; ariafeed @G/rush-over.ram; gshot over; wait 600; ariafeed @G/title.ram; gshot title; wait 600; ariafeed @G/castle.ram; gshot castle"
    drawn=$(grep -o 'ariafeed .*' "$log" | sed 's/asked 7,/few,/; s/asked [0-9]*,/many,/; s/ariafeed //; s/view pages://' | tr '\n' ';')
    [ "$drawn" = "castle.ram: few, drawn, Map;julius.ram: few, drawn, Map;rush.ram: few, drawn, Fight;rush-fight.ram: many, drawn, Fight;rush-fight.ram: many, nothing new, Fight;rush-fight.ram: many, nothing new, Fight;\
rush-later.ram: many, drawn, Fight;rush-over.ram: many, drawn, Fight;title.ram: many, drawn, Waiting;castle.ram: few, drawn, Map;" ] || bad "the modes: $drawn"
    [ "$(texts julius | tail -n 4 | tr '\n' ' ')" = "Menu Map Enemies Bosses " ] || bad "Julius' tabs: $(texts julius | tail -n 4 | tr '\n' ' ')"
    [ "$(texts rush | tr '\n' '|')" = "Boss Rush|No best time yet|Time|0:00.00|No fight right now|The time stands still until the next one starts.|Menu|Fight|" ] || bad "Boss Rush: $(texts rush | tr '\n' '|')"
    says fight "Best time 7:41.20"; says fight "3:08.55"; says fight "Enemy 106"; says fight "150 of 206 HP"; says later "3:09.55"; says later "30 of 206 HP"; says over "3:10.00"; says over "No fight right now"
    says title "Waiting for your save"; [ "$(texts castle | tail -n 7 | tr '\n' ' ')" = "Menu Map Now Souls Enemies Gear Progress " ] || bad "the castle's tabs again"
    # a state of the other mode loaded during a fight: the page from before the fight isn't one of that mode's
    run loaded "$ON" "$OPEN; ariafeed @G/castle.ram; $SOULS; wait 600; ariafeed @G/fight.ram; wait 600; ariafeed @G/julius.ram; gshot julius; wait 600; ariafeed @G/julius-hurt.ram; gtouch 521 448; wait 600; \
ariafeed @G/julius-fight.ram; wait 600; ariafeed @G/castle.ram; gshot castle; $SOULS; wait 600; ariafeed @G/fight.ram; wait 600; ariafeed @G/julius-fight.ram; wait 600; ariafeed @G/julius.ram; gshot after"
    drawn=$(grep -o 'view pages:[A-Z][a-z]*$' "$log" | uniq | sed 's/view pages://' | tr '\n' ' ')
    [ "$drawn" = "Waiting Map Souls Enemies Map Bosses Enemies Map Souls Enemies Map " ] || bad "a state loaded in a fight: $drawn"
    says julius "You are here"; says castle "To get now"; says after "Each boss beaten makes him"
    # and a castle's fight loaded during one of Boss Rush, or the other way round: each has its page
    run rushed "$ON" "$OPEN; ariafeed @G/rush-fight.ram; wait 600; ariafeed @G/fight.ram; wait 600; ariafeed @G/fight.ram; gshot fight; wait 600; ariafeed @G/castle.ram; gshot over; wait 600; \
ariafeed @G/fight.ram; wait 600; ariafeed @G/rush-fight.ram; wait 600; ariafeed @G/julius-fight.ram; wait 600; ariafeed @G/julius.ram"
    drawn=$(grep -o 'view pages:[A-Z][a-z]*$' "$log" | uniq | sed 's/view pages://' | tr '\n' ' ')
    [ "$drawn" = "Waiting Fight Enemies Map Enemies Fight Enemies Map " ] || bad "a fight loaded in Boss Rush: $drawn"
    says fight "Fighting Enemy 33"; says over "To get now"
    # Julius: his HP and MP on the map, ten bosses, and nothing of souls or items on any page
    run julius "$ON\nkiwami_aria_spoilers = all" "$OPEN; ariafeed @G/julius.ram; gshot map; wait 600; ariafeed @G/julius-hurt.ram; gshot hurt; gtouch 521 448; gshot bosses; wait 600; ariafeed @G/julius.ram; gtouch 300 104; gshot boss; \
gtouch 118 448; gshot back; gtouch 533 162; gshot room; gtouch 521 448; wait 600; ariafeed @G/julius-fight.ram; wait 600; ariafeed @G/julius-fight.ram; gshot fight; wait 600; ariafeed @G/julius.ram; gshot after"
    says map "210"; says hurt "60"; is hurt 482 246 f06858 "nearly no HP"; logged "ariafeed julius.ram: asked [0-9]*, nothing new, view pages:Bosses$"
    says bosses "1 of 10"; silent bosses "Longest Enemy Name|within reach"; says boss "Enemy 33"; says boss "Yes"; says room "Exits: Castle Corridor (up, not visited), Castle Corridor (right)"
    says fight "Fighting Enemy 106"; says fight "90 of 206 HP"; says after "1 of 10"
    never "aria text: .*([Ss]oul|[Ii]tem|Leaves|Bullet|Guardian|Enchanted|Ability|Weapon|Armor|Accessory|[Gg]old|To get now)"

    # the lists scrolled to their last rows, and no further
    run scroll "$ON" "$OPEN; ariafeed @G/full.ram; $GEAR; gshot top; $(drag 470 390 470 110); gshot down; $(drags 470 390 470 110 12); gshot end; $(drag 470 390 470 110); gshot last"
    differ top down; differ down end; same end last
    says end "Weapon 57 x9"; silent end "^Weapon 0 "

    # the corner, the Companion button and F
    run switch "$ON" "$OPEN; ariafeed @G/gear.ram; $GEAR; gshot gear; gtouch 600 28; gshot menu; gtouch 600 28; gshot back; gbutton f; gbutton f; gbutton back; gbutton back"
    logged "gtouch 600 28: action 0 keys 0 view game$"
    logged "gtouch 600 28: action 0 keys 0 view pages:Gear$"
    b=$(grep -E 'gbutton ' "$log" | sed 's/.*gbutton //' | tr '\n' ';')
    [ "$b" = "f: switched view game;f: nothing view game;back: switched view pages:Gear;back: switched view game;" ] || bad "the buttons: $b"
    differ gear menu; same gear back

    # upstream's game companion there too: its pages until the ROM is confirmed, for another ROM of that name for good
    # (nothing asked by this one); then this one's, with the menu behind them and not the other's pages
    run both "$ON" "home 0; gcpanel 1 $PWD/system/rootfs/usr/share/banana/companions @ROM; gshot theirs; ariapanel 1 @C @G/other.gba; ariahost; \
gshot other; ariafeed @G/gear.ram; gcfeed -; gcpanel 1 $PWD/system/rootfs/usr/share/banana/companions @ROM; ariapanel 1 @C @ROM; ariahost; ariafeed @G/gear.ram; $GEAR; gshot gear; gbutton f; gshot menu"
    logged "gcpanel .*: companion Castlevania: Aria of Sorrow$"
    logged "aria companion: not the USA release: [0-9a-f]{40}$"
    logged "ariahost: -2 view gc:status$"
    logged "ariafeed gear.ram: asked 0, .* view gc:status$"
    logged "ariahost: 1 view pages:Waiting$"
    logged "ariafeed gear.ram: asked [1-9][0-9]*, drawn, view pages:Map$"
    shown other; differ other gear
    cmp -s "$OUT/$size-both-menu-bot.png" "$OUT/$size-switch-menu-bot.png" || bad "the menu isn't the one without upstream's companion"
    # without it: the tiles, with nothing of a companion
    run other "$ON" "home 0; ariapanel 1 @C @G/other.gba; ariahost; ariafeed @G/gear.ram; gtouch 600 28"
    logged "ariahost: -2 view $"; logged "ariafeed gear.ram: asked 0, .* view $"
    # and one that can't be read
    run none "$ON" "home 0; ariapanel 1 @C /nonexistent.gba; ariahost"
    logged "ariapanel: companion none$"

    # the game panel after it is upstream's again
    run after "$ON" "$OPEN; ariafeed @G/gear.ram; gamepanel 1 /nonexistent.gba; gtouch 300 300; gshot tiles"
    logged "gamepanel /nonexistent.gba: companion none"
    logged "gtouch 300 300: action [0-9]+ keys 0 view $"

    # Light and Glass
    for theme in light glass-dark plaza-light; do
        case $theme in light) v=light;; *) v=user:$theme;; esac
        run $theme "$ON\ntheme = $v" "$OPEN; gshot wait; ariafeed @G/tall.ram; gshot map; ariafeed @G/full.ram; $GEAR; gshot gear"
        shown wait; shown map; shown gear
        ! cmp -s "$OUT/$size-$theme-gear-bot.png" "$OUT/$size-gear-full-bot.png" || bad "Gear is Dark's"
    done
    [ -e "$OUT/$size.failed" ] || echo "aria-ui: $size: all checks passed"
}
# a finger from one point to another, in px of a 640x480 panel; and that a few times
drag() { echo "gbdrag $(echo "$*" | awk -v k="$k" '{ for (i = 1; i <= 4; i++) printf "%s%d", (i > 1 ? " " : ""), $i * k }')"; }
drags() { d=$(drag "$1" "$2" "$3" "$4"); i=1; while [ $i -lt "$5" ]; do printf '%s; ' "$d"; i=$((i + 1)); done; echo "$d"; }

# the two sizes side by side, each with files of its own
for size in 640x480 1024x768; do
    k=$(echo $size | awk -Fx '{ print $2 / 480 }')
    checks > "$OUT/$size.out" 2>&1 &
done
(gbads) > "$OUT/any.out" 2>&1 || echo "FAIL gbads: exited $?" >> "$OUT/any.out"
wait
cat "$OUT/any.out" "$OUT/640x480.out" "$OUT/1024x768.out"
[ ! -s "$OUT/any.out" ] && [ ! -e "$OUT/640x480.failed" ] && [ ! -e "$OUT/1024x768.failed" ] && [ "$(grep -c 'all checks passed$' "$OUT/640x480.out" "$OUT/1024x768.out" | grep -c ':1$')" = 2 ] || exit 1
echo "aria-ui: all checks passed ($OUT)"
