#!/usr/bin/env python3
"""Writes src/game/lits.h: where the texts and numbers of the two BASIC
programs are, by line and by their order in the line. The header has places and
lengths, and no text.

usage: tools/map/lits.py [-l]     -l lists the texts instead
"""
import os
import sys

import tape

BEEP, DATA = 0xD7, 0xE4


def main():
    out = []
    show = '-l' in sys.argv
    for name, n, offset, length, at in tape.text():
        body = tape.load(n)[offset:offset + length]
        if name in ('mchars', 'chars'):
            out.append(f'#define AT_{name.upper()} {at}U')
            continue
        for number, start, line in tape.program(body):
            k, beeps = 0, []
            for place, what in tape.walk(line):
                if isinstance(what, bytes):
                    if what:
                        out.append(f'#define {name}{number}_{k} {at + start + place}U, {len(what)}')
                        if (name, number) == ('L', 30):
                            out.append(f'#define L30_AT {at + start + place}U\n#define L30_SIZE {len(what)}')
                        if show:
                            print(f'{name}{number}_{k}', len(what), what)
                    k += 1
                elif what == BEEP:
                    beeps.append(place)
                elif what == DATA and place == 0:
                    out.append(f'#define {name}{number}_DATA {at + start + place + 1}U')
            if len(beeps) > 1:
                out.append(f'#define {name}{number}_TUNE {at + start + beeps[0] + 1}U')
    out.append(f'#define TEXT_SIZE {at + length}U')
    if show:
        return
    with open(os.path.join(tape.TOP, 'src', 'game', 'lits.h'), 'w') as f:
        f.write('/* Written by tools/map/lits.py: places in the original\'s two BASIC programs.\n'
                ' * PROGRAMline_n is string n of a line, as its offset in the texts and its length.\n'
                ' * G is the quiz, E the editor, L and M are their loaders. */\n'
                '#ifndef LITS_H\n#define LITS_H\n\n' + '\n'.join(out) + '\n\n#endif\n')


main()
