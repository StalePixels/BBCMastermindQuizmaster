#!/usr/bin/env python3
"""Runs an original with a list of keys, and keeps its screens.

usage: test/original.py game|editor KEYS LOG [TAPE.tzx ...]

KEYS has one key to a line. LOG gets the screen each time the original waits
for a key. The other tapes go behind the program's. PINESY is the Pinesy
binary and MM_ROM the ROM of the 48K Spectrum.
"""
import os
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PARTS = {'game': ('BBC Mastermind.tzx', '530 9810', '400', '1'),
         'editor': ('BBC Mastermind Quizmaster.tzx', '7530 9410 4056', '490 570', '')}


def setting(name, what):
    if not os.environ.get(name):
        sys.exit(f'set {name} to {what}')
    return os.environ[name]


def main():
    part, keys, log = sys.argv[1:4]
    tape, waits, stops, order = PARTS[part]
    folder = os.path.abspath(log) + '.run'
    os.makedirs(os.path.join(folder, 'roms', 'spectrum'), exist_ok=True)
    with open(setting('MM_ROM', 'the ROM of the 48K Spectrum'), 'rb') as f, \
            open(os.path.join(folder, 'roms', 'spectrum', 'spectrum.rom'), 'wb') as g:
        g.write(f.read())
    data = open(os.path.join(TOP, 'original', tape), 'rb').read()
    for more in sys.argv[4:]:
        data += open(more, 'rb').read()[10:]
    with open(os.path.join(folder, 'tape.tzx'), 'wb') as f:
        f.write(data)
    env = dict(os.environ, MM_LOG=os.path.abspath(log), MM_KEYS=os.path.abspath(keys), MM_WAITS=waits,
               MM_STOPS=stops, SDL_VIDEODRIVER='dummy')
    if order:
        env['MM_ORDER'] = order
    args = ['timeout', '-k', '5', '900', setting('PINESY', 'the Pinesy binary'), '--', 'spectrum',
            '-rompath', os.path.join(folder, 'roms'), '-cass', os.path.join(folder, 'tape.tzx'),
            '-video', 'none', '-sound', 'none', '-nothrottle', '-skip_gameinfo',
            '-autoboot_script', os.path.join(TOP, 'test', 'original.lua'), '-autoboot_delay', '0']
    for kind in ('cfg', 'nvram', 'snapshot'):
        args += [f'-{kind}_directory', os.path.join(folder, kind)]
    with open(os.path.join(folder, 'out'), 'w') as f:
        subprocess.run(args, env=env, stdout=f, stderr=f)
    print(open(log).read()[-60:].strip()[-60:])


main()
