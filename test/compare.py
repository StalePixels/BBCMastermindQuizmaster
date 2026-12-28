#!/usr/bin/env python3
"""Plays lists of keys in the originals and in our C code, and compares the 24
rows of text at every key.

usage: test/compare.py [LIST ...]      no name: all of test/lists

LIST.keys starts with "game" or "editor" and the data tapes to put behind the
program: A, B. A game has the number of questions in a round first. Then come the keys: a word in quotes is typed letter by letter,
ENTER, DELETE and SPACE are keys, and @mix, @right, @wrong and @pass play a
round. PINESY is the Pinesy binary and MM_ROM the ROM of the 48K Spectrum. The
exit status is 0 when every screen agrees.
"""
import concurrent.futures
import os
import shlex
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(TOP, 'build', 'test')
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import tape  # noqa: E402

TAPES = {'A': tape.FILES[1], 'B': tape.FILES[2]}


def shapes():
    """{8 bytes: character code} for everything that the programs print."""
    rom = open(os.environ['MM_ROM'], 'rb').read()
    out = {}
    udg = tape.load(0)[2263:2263 + 167] + b'\0'
    for n in range(20, -1, -1):
        out[udg[n * 8:n * 8 + 8]] = 144 + n
    out[bytes((60, 66, 157, 149, 157, 145, 82, 60))] = 144
    for n in range(16):
        half = [(0x0F if b & 1 else 0) | (0xF0 if b & 2 else 0) for b in (n, n >> 2)]
        out[bytes(half[:1] * 4 + half[1:] * 4)] = 128 + n
    for n in range(127, 31, -1):
        out[rom[0x3D00 + (n - 32) * 8:][:8]] = n
    return out


def rows(scr, table):
    out = []
    for r in range(24):
        t = ''
        for c in range(32):
            cell = bytes(scr[(r & 24) << 8 | y << 8 | (r & 7) << 5 | c] for y in range(8))
            code = table.get(cell) or table.get(bytes(b ^ 255 for b in cell)) or 63
            t += ' ' if code in (128, 143) else '#' if code > 126 else chr(code)
        out.append(t)
    return out


def play(name):
    words = shlex.split(open(os.path.join(TOP, 'test', 'lists', name + '.keys')).read())
    part, words = words[0], words[1:]
    share = int(words.pop(0)) if part == 'game' else 0
    tapes = []
    while words[0] in TAPES:
        tapes.append(os.path.join(TOP, 'original', TAPES[words.pop(0)]))
    keys = []
    for w in words:
        keys += [w] if w in ('ENTER', 'DELETE', 'SPACE') or w[0] == '@' else ['SPACE' if c == ' ' else c for c in w]
    base = os.path.join(OUT, name)
    with open(base + '.keys', 'w') as f:
        f.write('\n'.join(keys) + '\n')
    subprocess.run([sys.executable, os.path.join(TOP, 'test', 'original.py'), part, base + '.keys', base + '.log'] + tapes,
                   stdout=subprocess.DEVNULL)
    log = [l.split(' ') for l in open(base + '.log')]
    if log[-1][0] not in ('END', 'STOP'):
        return f'{name}: the original stopped with {log[-1][0]}'
    pressed = [l for l in log if l[0] == 'KEY']
    table = shapes()
    screens = [rows(bytes.fromhex(l[-1]), table) for l in pressed]
    # The time of a round decides what comes next. Ours is not as slow between
    # two keys, so it gets the original's decisions: is the round over after
    # this key, and is it over when the next question comes?
    typed, asked = [], 0
    for n, l in enumerate(pressed):
        after = later = 0
        if 'SCORE' in screens[n][15] and l[1] == 'ENTER':
            asked += 1
            if n + 1 < len(pressed):
                if 'SCORE' in screens[n + 1][15]:
                    later = 9000 if 'STARTED' in screens[n + 1][10] else 0
                elif asked < share:
                    after = 9000
        elif 'SCORE' not in screens[n][15]:
            asked = 0
        typed.append(f'{l[1]}\t{after} {later}\n')
    with open(base + '.typed', 'w') as f:
        f.writelines(typed)
    r = subprocess.run([os.path.join(OUT, 'host'), part, base + '.typed', base + '.ours', os.path.join(TOP, 'original')],
                       cwd=OUT, capture_output=True, text=True)
    if r.returncode:
        return f'{name}: ours stopped: {r.stderr[:2000]}'
    ours = [l.split(' ') for l in open(base + '.ours')]
    bad = []
    if len([l for l in ours if l[0] == 'KEY']) != len(pressed):
        bad.append(f'{name}: ours took {len(ours) - 1} of {len(pressed)} keys')
    gaps = []
    for n, (a, b) in enumerate(zip(pressed, ours)):
        theirs = screens[n]
        text = bytes.fromhex(b[-1])
        mine = [''.join(' ' if c in (128, 143) else '#' if c > 126 else chr(c) for c in text[i:i + 32]) for i in range(0, 768, 32)]
        if n:
            gaps.append((int(a[3]) - int(pressed[n - 1][3]), int(b[2]) - int(ours[n - 1][2]), n))
        for r in range(24):
            if theirs[r] != mine[r]:
                bad.append(f'{name}: key {n} ({a[1]}, line {a[2]}) row {r}\n  original {theirs[r]!r}\n  ours     {mine[r]!r}')
    with open(base + '.times', 'w') as f:
        f.writelines(f'{n} {a} {b} {pressed[n][1]} {pressed[n][2]}\n' for a, b, n in gaps)
    return '\n'.join(bad[:12]) or f'{name}: {len(pressed)} screens agree'


def main():
    for what in ('PINESY', 'MM_ROM'):
        if not os.environ.get(what):
            sys.exit(f'set {what}')
    os.makedirs(OUT, exist_ok=True)
    src = [os.path.join(TOP, p) for p in ('test/host/host.c', 'src/quiz/quiz.c', 'src/editor/editor.c', 'src/game/common.c', 'src/game/lit.c')]
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-O1', '-g', '-fsanitize=address,undefined', '-Dutoa=host_utoa', '-include', os.path.join(TOP, 'test', 'host', 'host.h'),
                    '-I' + os.path.join(TOP, 'src'), '-o', os.path.join(OUT, 'host')] + src, check=True)
    names = sys.argv[1:] or sorted(n[:-5] for n in os.listdir(os.path.join(TOP, 'test', 'lists')))
    with concurrent.futures.ThreadPoolExecutor(6) as pool:
        said = list(pool.map(play, names))
    print('\n'.join(said))
    sys.exit(not all(s.endswith('screens agree') for s in said))


main()
