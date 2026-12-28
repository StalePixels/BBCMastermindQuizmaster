"""The four original files: their tape blocks, and the two BASIC programs.

The texts, the numbers and the character shapes that the game takes from the
player's files are laid end to end in RAM in the order of TEXT below. An
offset into that row is what src/game/lits.h holds.
"""
import os
import struct

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FILES = ('BBC Mastermind.tzx', 'BBC Mastermind - Data - Side A.tzx',
         'BBC Mastermind - Data - Side B.tzx', 'BBC Mastermind Quizmaster.tzx')
KINDS = ('program', 'numbers', 'characters', 'bytes')


def load(n):
    with open(os.path.join(TOP, 'original', FILES[n]), 'rb') as f:
        return f.read()


def blocks(n):
    """The tape blocks of file n: a dict for each, in order."""
    data, at, out, head = load(n), 10, [], None
    assert data[:8] == b'ZXTape!\x1a'
    while at < len(data):
        kind = data[at]
        if kind == 0x30:
            at += 2 + data[at + 1]
        elif kind == 0x32:
            at += 3 + struct.unpack_from('<H', data, at + 1)[0]
        elif kind == 0x10:
            size = struct.unpack_from('<H', data, at + 3)[0]
            body = data[at + 5:at + 5 + size]
            check = 0
            for b in body:
                check ^= b
            assert check == 0, (n, at)
            if body[0] == 0:
                kind, name, length, p1, p2 = struct.unpack('<B10sHHH', body[1:18])
                head = {'type': KINDS[kind], 'name': name.decode('latin1').rstrip(), 'length': length,
                        'p1': p1, 'p2': p2, 'header': at + 5}
            else:
                assert head and head['length'] == size - 2
                out.append(dict(head, offset=at + 6))
                head = None
            at += 5 + size
        else:
            raise SystemExit(f'{FILES[n]}: block {kind:02x} at {at}')
    return out


def block(n, name):
    return next(b for b in blocks(n) if b['name'] == name)


# name, file, tape block: what the game loads as texts.
TEXT = (('G', 0, 'mmind'), ('E', 3, 'mmqm'), ('L', 0, 'prog1'), ('M', 3, 'prog'),
        ('mchars', 0, 'mchars'), ('chars', 0, 'chars'))


def text():
    """[(name, file, offset in the file, length, offset in RAM)]"""
    out, at = [], 0
    for name, n, b in TEXT:
        b = block(n, b)
        out.append((name, n, b['offset'], b['length'], at))
        at += b['length']
    return out


def program(data):
    """[(line number, offset of its first token, its bytes)]"""
    out, at = [], 0
    while at < len(data):
        number, size = struct.unpack('>H', data[at:at + 2])[0], struct.unpack('<H', data[at + 2:at + 4])[0]
        out.append((number, at + 4, data[at + 4:at + 4 + size]))
        at += 4 + size
    assert at == len(data)
    return out


def walk(line):
    """The tokens of a line with their places: numbers and colour codes are left out."""
    at = 0
    while at < len(line):
        c = line[at]
        if c == 14:
            at += 6
        elif 16 <= c <= 21:
            at += 2
        elif c == 0x22:
            end = line.index(0x22, at + 1)
            yield at + 1, line[at + 1:end]
            at = end + 1
        else:
            yield at, c
            at += 1
