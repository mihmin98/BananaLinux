#!/bin/sh
# The Game Boy Pokémon companion's committed data, and PokeDaisy's reference data (kiwami/GB-POKEMON.md). Run by
# kiwami/tests/ci.sh, or by hand:
#   kiwami/tests/gbpk-data.sh
set -e
cd "$(dirname "$0")/../.."

# the Game Boy Pokémon companion's data (kiwami/GB-POKEMON.md): the extraction scripts' committed outputs as SOURCES
# records them (neither PokeDaisy nor pret nor the ROMs needed), every value gbpk-symbols.txt asks for answered, the
# port's methods on made-up ROMs, and each data file a gb-pokemon-ram file whose addresses are all WRAM or HRAM,
# beside PokeDaisy's LICENSE and NOTICE
python3 -I kiwami/tools/pret-extract.py --check
python3 -I kiwami/tools/pokedaisy-extract.py --check
python3 -I kiwami/tools/gbpk-port.py --check
python3 -I kiwami/tools/gbpk-port.py --self-test
G=kiwami/rootfs/usr/share/banana/companions/gb-pokemon
for f in LICENSE NOTICE SOURCES; do [ -s "$G/$f" ] || { echo "gb-pokemon: no $f in $G" >&2; exit 1; }; done
grep -qF 'Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy' "$G/NOTICE" ||
    { echo "gb-pokemon: $G/NOTICE hasn't PokeDaisy's attribution line" >&2; exit 1; }
python3 -I - "$G"/*.ram.json <<'EOF'
import json, sys
for f in sys.argv[1:]:
    d = json.load(open(f, encoding='utf-8'))
    if d.get('kind') != 'gb-pokemon-ram' or d.get('schema') != 1:
        sys.exit('gb-pokemon: %s isn\'t a gb-pokemon-ram file' % f)
    if not d.get('releases') or any(len(r.get('sha1', '')) != 40 for r in d['releases']) or not d.get('ram'):
        sys.exit('gb-pokemon: %s has no releases or no ram' % f)
    for k, v in d['ram'].items():
        a = int(v['addr'], 16)
        if not (0xC000 <= a <= 0xDFFF or 0xFF80 <= a <= 0xFFFE) or not 0 <= v['bank'] <= 7:
            sys.exit('gb-pokemon: %s: ram.%s at %d:%s is neither WRAM nor HRAM' % (f, k, v['bank'], v['addr']))
print('gb-pokemon: %d data files checked' % (len(sys.argv) - 1))
EOF

# PokeDaisy's reference data (kiwami/data/pokedaisy/, written by pokedaisy-extract.py --reference, checked against its
# SOURCES above): its LICENSE and NOTICE, every file JSON, none of it in the image's overlay, and none of twenty of the
# games' species, move and item names (in capitals and in title case) in it or in the image's data, but where a guide
# names its bosses and places, and in text.json, PokeDaisy's own words, which name what they talk about (and none in the
# port's output, kiwami/tools/gbpk-port.json, made from the player's ROMs)
P=kiwami/data/pokedaisy
for f in LICENSE NOTICE README.md SOURCES; do [ -s "$P/$f" ] || { echo "pokedaisy: no $f in $P" >&2; exit 1; }; done
grep -qF 'Based on PokeDaisy by Lidor Itzhari - https://github.com/lidor30/pokedaisy' "$P/NOTICE" ||
    { echo "pokedaisy: $P/NOTICE hasn't PokeDaisy's attribution line" >&2; exit 1; }
[ -z "$(find kiwami/rootfs -path '*pokedaisy*')" ] || { echo "pokedaisy: the reference data is in the overlay" >&2; exit 1; }
python3 -I - "$P"/*/*.json "$G"/*.json kiwami/tools/gbpk-port.json <<'EOF'
import json, os, re, sys
NAMES = ['BULBASAUR', 'CHARMANDER', 'PIKACHU', 'MEWTWO', 'CHIKORITA', 'LUGIA', 'TREECKO', 'RAYQUAZA', 'TURTWIG', 'SNIVY',
         'THUNDERBOLT', 'FLAMETHROWER', 'EARTHQUAKE', 'HYPER BEAM', 'TACKLE', 'MASTER BALL', 'RARE CANDY', 'LEFTOVERS',
         'FULL RESTORE', 'NUGGET']
NAMES += [n.title() for n in NAMES]
FOUND = re.compile(r'\b(%s)\b' % '|'.join(re.escape(n) for n in NAMES))
GUIDE_NAMES = {'title', 'where', 'name', 'foe', 'places'}     # a guide's bosses and places


def walk(v, path, guide):
    if isinstance(v, dict):
        for k, x in v.items():
            if not (guide and k in GUIDE_NAMES):
                walk(x, path + '.' + k, guide)
    elif isinstance(v, list):
        for i, x in enumerate(v):
            walk(x, '%s[%d]' % (path, i), guide)
    elif isinstance(v, str) and FOUND.search(v):
        sys.exit('pokedaisy: %s%s names %s, one of the games\' own' % (f, path, FOUND.search(v).group()))


n = 0
for f in sys.argv[1:]:
    d = json.load(open(f, encoding='utf-8'))
    base = os.path.basename(f)
    if base == 'text.json':
        continue
    walk(d, '', base == 'guide.json' or d.get('kind') == 'nds-pokemon-guide')
    n += 1
print('pokedaisy: %d files parse, none names the games\' content (%d text.json kept whole)' %
      (n, sum(os.path.basename(f) == 'text.json' for f in sys.argv[1:])))
EOF
