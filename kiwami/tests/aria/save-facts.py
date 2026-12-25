#!/usr/bin/env python3
# What a save slot of Castlevania: Aria of Sorrow (USA) says of the progress, and nothing else of it: the visited cells,
# the items picked up, the souls owned, the game's flags, warp rooms, bosses beaten and the difficulty. No name, no play
# time, no gold or level. aria-units and aria-rules.sh --verify read what it writes (progress-49.txt, progress-99.txt).
#   python3 -I kiwami/tests/aria/save-facts.py <game.srm> <slot 0-5>
import struct
import sys

SLOT, SIZE = 0x10, 0x47C            # the first slot, and each one's size
PLAYER = 0x1325C                    # the slot's start is this part of the work RAM (0x190 bytes)
HEADER, STATE = 0x190, 0x1B0        # then its header, and the RAM from 0xB4 on
SOULS = ((0x1331C, 28, 55), (0x13354, 13, 24), (0x1336E, 18, 35))


def main():
    if len(sys.argv) != 3 or sys.argv[2] not in '012345':
        sys.exit('usage: save-facts.py <game.srm> <slot 0-5>')
    with open(sys.argv[1], 'rb') as f:
        sram = f.read()
    s = sram[SLOT + int(sys.argv[2]) * SIZE:][:SIZE]
    if len(s) < SIZE or struct.unpack_from('<I', s, HEADER + 0x18)[0] in (0, 0xFFFFFFFF):
        sys.exit('save-facts: slot %s is empty' % sys.argv[2])

    def player(a):
        return s[a - PLAYER]

    def state(a):
        return s[STATE + a - 0xB4]

    def bits(a, n):
        return [i for i in range(n) if state(a + i // 8) >> (i % 8) & 1]

    print('# aria progress 1')
    print('hard %d' % (s[HEADER + 13] >> 4 != 0))
    print('bosses %x' % (state(0x37E) | state(0x37F) << 8))
    print('warps %x' % state(0x378))
    print('flags', *bits(0x33C, 256))
    print('taken', *bits(0x360, 192))
    souls, first = [], 0
    for at, size, n in SOULS:
        souls += [first + i for i in range(n)
                  if any(player(at + g * size + i // 2) >> (4 * (i % 2)) & 15 for g in (0, 1))]
        first += n
    souls += [first + i for i in range(6) if player(0x13396) >> i & 1]
    print('souls', *souls)
    for y in range(40):
        row = 0
        for half in (0, 1):
            row |= struct.unpack_from('<I', s, STATE + 8 * (40 * half + y) + 4)[0] << (32 * half)
        print('row %d %x' % (y, row))


main()
