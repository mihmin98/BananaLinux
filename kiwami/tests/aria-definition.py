#!/usr/bin/env python3
# Upstream's definition of Castlevania: Aria of Sorrow, as the fork corrects it (docs/FORK.md, What the fork shadows):
# it describes this game's souls and bosses, not Dawn of Sorrow's, and its Spanish has every text the fork changed.
#   python3 -I kiwami/tests/aria-definition.py [companions folder]
import json, os, sys

D = sys.argv[1] if len(sys.argv) > 1 else 'system/rootfs/usr/share/banana/companions'
F = 'castlevania-aria-of-sorrow.json'
# collectedPickupFlags' first bits, the ten souls that lie in the castle, and bossEventFlags' (the ROM's room lists and
# the MIT decompilation's game_state_flags.h; the flags there of Minotaur and Man-Eater are Boss Rush's alone)
SOULS = {1: 'Grave Keeper', 2: 'Flying Armor', 3: 'Malphas', 4: 'Skeleton Blaze', 5: 'Hippogryph', 6: 'Undine',
         7: 'Skula', 8: 'Giant Bat', 9: 'Galamoth', 10: 'Black Panther'}
BOSSES = {0: 'Graham', 1: 'Death', 2: 'Julius', 4: 'Headhunter', 5: 'Legion', 6: 'Balore', 7: 'Chaos',
          10: 'Manticore', 11: 'Creaking Skull', 12: 'Big Golem', 15: 'Great Armor'}
bad = []


def check(ok, what):
    if not ok:
        bad.append(what)


def texts(v):
    if isinstance(v, dict):
        for x in v.values():
            yield from texts(x)
    elif isinstance(v, list):
        for x in v:
            yield from texts(x)
    elif isinstance(v, str):
        yield v


def wrong(all_text, lang):
    for n in ('Doppelganger', 'Rahab'):
        check(n not in all_text, '%s: names %s, which has no soul in this game' % (lang, n))
    for n in ('ice block', 'slide-breaking', 'hielo'):
        check(n not in all_text, '%s: says "%s", but Balore\'s soul is a punch here' % (lang, n))


d = json.load(open(os.path.join(D, F), encoding='utf-8'))
es = json.load(open(os.path.join(D, 'lang/es', F), encoding='utf-8'))['strings']
widgets = [w for p in d['pages'] for w in p['widgets']]


def widget(kind, label):
    w = [w for w in widgets if w['type'] == kind and w.get('label') == label]
    check(len(w) == 1, 'no single %s "%s"' % (kind, label))
    return w[0] if w else {}


wrong('\n'.join(texts(d)), 'en')
wrong('\n'.join(list(es) + list(es.values())), 'es')
tips = [w['text'] for w in widgets if w['type'] == 'static' and w.get('title') == 'Tips']
souls = [w['text'] for w in widgets if w['type'] == 'static' and 'Ability souls:' in w['text']]
check(len(tips) == 1 and len(souls) == 1, 'no single Tips text and souls text')
check(tips and 'needs the Flame Demon, Giant Bat and Succubus souls' in tips[0],
      'en: the true ending needs the Flame Demon, Giant Bat and Succubus souls')
check(tips and 'Flame Demon, Giant Bat y Succubus' in es.get(tips[0], ''),
      'es: the true ending needs the Flame Demon, Giant Bat and Succubus souls')
for name, w, want in (('Event souls', widget('flags', 'Event souls'), SOULS), ('Bosses', widget('flags', 'Bosses'), BOSSES)):
    have = {i: n for i, n in enumerate(w.get('items', [])) if n}
    check(have == want, '%s: %s, not %s' % (name, sorted(have.items() - want.items()), sorted(want.items() - have.items())))
check(widget('count', 'Ability soul flags').get('total') == 6, 'the ability souls aren\'t 6')
n = widget('count', 'Bosses beaten')
mask = sum(1 << b for b in BOSSES)
check(n.get('value') == 'band(bosses, 0x%04X)' % mask, 'the count\'s mask is %s, not 0x%04X' % (n.get('value'), mask))
check(n.get('total') == len(BOSSES), 'the count is of %s bosses, not %d' % (n.get('total'), len(BOSSES)))
for t in tips + souls:
    check(es.get(t), 'es: no Spanish for "%s..."' % t[:60])
shown = set(texts([d['title'], d['enums'], d['pages']]))
for k in es:
    check(k in shown, 'es: translates "%s...", which the definition doesn\'t say' % k[:60])
for b in bad:
    print('aria-definition: ' + b, file=sys.stderr)
if bad:
    sys.exit(1)
print('aria-definition: %d event souls, %d bosses, the ending and the Spanish checked' % (len(SOULS), len(BOSSES)))
