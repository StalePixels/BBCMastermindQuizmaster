#!/usr/bin/env python3
"""Plays lists of keys on a Next and compares every screen with the same C code
on the computer, which compare.py has compared with the originals.

usage: test/next/next.py [game] [editor]

In a list, the first key is that of the start screen. OVER is ENTER at the end
of the two minutes. @B0:1 is the answer to question 1 of the first quiz of tape
side B, and @B0:1:key its keyword. PINESY_HARNESS is the folder of pinesy-harness and
PINESY_HARNESS_IMAGES a folder for the SD cards. BUILD_TYPE is debug or release.
The quiz that the editor saves on the card is at build/test/next/MY.TAP after
the run.
"""
import concurrent.futures
import os
import re
import shlex
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, 'build', 'test', 'next')
BUILD = os.path.join(TOP, 'build', os.environ.get('BUILD_TYPE', 'debug'))
NAME = 'BBCMastermindQuizmaster'
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import tape  # noqa: E402

NAMED = ('ENTER', 'DELETE', 'SPACE', 'BREAK', 'OVER')


def setting(name, what):
    if not os.environ.get(name):
        sys.exit(f'set {name} to {what}')
    return os.environ[name]


def of_tape(word):
    """@B0:1 and @B0:1:key"""
    where, n = word[1:].split(':')[:2]
    side = tape.blocks('AB'.index(where[0]) + 1)
    at = side[int(where[1]) * 2 + 1]['offset'] + 7 + (int(n) - 1) * 60 + (30 if word.endswith(':key') else 0)
    return tape.load('AB'.index(where[0]) + 1)[at:at + 30].decode('latin1').rstrip()


def typed(name):
    out = []
    for w in shlex.split(open(os.path.join(HERE, name + '.keys')).read()):
        if w[0] == '@':
            w = of_tape(w)
        for k in [w] if w in NAMED else w:
            out.append('ENTER\t9000 9000' if k == 'OVER' else ('SPACE' if k == ' ' else k) + '\t0 0')
    return out


def text(row):
    """Codes that differ between the two: a cursor, a sign with its paper."""
    return ''.join(' ' if c in (128, 143) else chr(c - 22) if c in (166, 167) else chr(c) for c in bytes.fromhex(row))


def play(name):
    folder = os.path.join(OUT, name)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    keys = typed(name)
    for part, some in (('next', keys), ('host', keys[1:])):
        with open(os.path.join(folder, part + '.typed'), 'w') as f:
            f.write('\n'.join(some) + '\n')
    r = subprocess.run([os.path.join(OUT, 'host'), name, 'host.typed', 'host.log', os.path.join(TOP, 'original')],
                       cwd=folder, env=dict(os.environ, HOST_TAPES='1'), capture_output=True, text=True)
    if r.returncode:
        return f'{name}: the C code on the computer stopped: {r.stderr[:1000]}'
    env = dict(os.environ, MM_LOG=os.path.join(folder, 'next.log'), MM_KEYS=os.path.join(folder, 'next.typed'),
               MM_MAP=os.path.join(BUILD, 'tmp', NAME + '.map'), MM_NEX=os.path.join(BUILD, NAME + '.nex'), MM_OUT=OUT,
               MM_ORDER_AT='2' if name == 'game' else '0',
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=os.path.join(folder, 'runs'),
               PINESY_HARNESS_IMAGES=os.path.join(setting('PINESY_HARNESS_IMAGES', 'a folder for the SD cards'), name))
    run = os.path.join(setting('PINESY_HARNESS', 'the folder of pinesy-harness'), 'run.py')
    said = subprocess.run([sys.executable, run, os.path.join(HERE, 'next.scn'), '--keep-image'], env=env, capture_output=True, text=True).stdout
    image = re.search(r'-hard1 (\S+)', said)
    if image:
        for what in ('MY.TAP', 'PRINTER.TXT'):
            subprocess.run(['hdfmonkey', 'get', image[1], '/mm/' + what, os.path.join(folder, what)], capture_output=True)
        os.unlink(image[1])
    if not os.path.exists(os.path.join(folder, 'next.log')):
        return f'{name}: the program did not start\n{said[-1500:]}'
    ours = [l.split(' ') for l in open(os.path.join(folder, 'next.log'))][1:]
    want = [l.split(' ') for l in open(os.path.join(folder, 'host.log'))]
    bad = []
    if len([l for l in ours if l[0] == 'KEY']) != len(keys) - 1:
        bad.append(f'{name}: the Next took {len(ours)} of {len(keys)} keys. Its last line: {" ".join(ours[-1])[:200]}')
    for n, (a, b) in enumerate(zip(ours, want)):
        if a[0] != 'KEY' or b[0] != 'KEY':
            break
        mine, his = text(a[-1]), text(b[-1])
        for r in range(24):
            if mine[r * 32:r * 32 + 32] != his[r * 32:r * 32 + 32]:
                bad.append(f'{name}: key {n} ({a[1]}) row {r}\n  Next     {mine[r * 32:r * 32 + 32]!r}\n  computer {his[r * 32:r * 32 + 32]!r}')
    paper = os.path.join(folder, 'PRINTER.TXT')
    if os.path.exists(paper):
        lines = [[l.rstrip() for l in open(p, newline=None)] for p in (paper, os.path.join(folder, 'printer.txt'))]
        if lines[0] != lines[1]:
            bad.append(f'{name}: PRINTER.TXT differs')
    else:
        bad.append(f'{name}: no PRINTER.TXT')
    if name == 'editor':
        tap = open(os.path.join(folder, 'MY.TAP'), 'rb').read() if os.path.exists(os.path.join(folder, 'MY.TAP')) else b''
        saved = open(os.path.join(folder, 'saved.bin'), 'rb').read()
        if tap[24 + 5:][:16000] + tap[16061:][:6000] != saved or len(tap) != 22062:
            bad.append(f'{name}: MY.TAP differs')
    return '\n'.join(bad[:10]) or f'{name}: {len(keys) - 1} screens agree, and the files'


def main():
    os.makedirs(OUT, exist_ok=True)
    names = ('BBC Mastermind.tzx', 'BBC Mastermind - Data - Side A.tzx', 'BBC Mastermind - Data - Side B.tzx',
             'BBC Mastermind Quizmaster.tzx')
    for short, name in zip('ABCD', names):
        shutil.copyfile(os.path.join(TOP, 'original', name), os.path.join(OUT, short + '.TZX'))
    src = [os.path.join(TOP, p) for p in ('test/host/host.c', 'src/quiz/quiz.c', 'src/editor/editor.c', 'src/game/common.c', 'src/game/lit.c')]
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-O1', '-g', '-fsanitize=address,undefined', '-DROW_BOARD=1',
                    '-Dutoa=host_utoa', '-include', os.path.join(TOP, 'test', 'host', 'host.h'),
                    '-I' + os.path.join(TOP, 'src'), '-o', os.path.join(OUT, 'host')] + src, check=True)
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        said = list(pool.map(play, sys.argv[1:] or ('game', 'editor')))
    print('\n'.join(said))
    sys.exit(not all(s.endswith('and the files') for s in said))


main()
