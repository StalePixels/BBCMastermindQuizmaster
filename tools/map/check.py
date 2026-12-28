#!/usr/bin/env python3
"""Decodes everything in map.json to build/map, and lists the bytes of the
original files that are in no item. The exit status is 0 when all of it fits.
"""
import json
import os
import sys

import tape

OUT = os.path.join(tape.TOP, 'build', 'map')


def font(data, count):
    """Characters as text, 16 to a row."""
    out = []
    data += bytes(count * 8 - len(data))
    for first in range(0, count, 16):
        for y in range(8):
            out.append(' '.join(f'{data[c * 8 + y]:08b}' for c in range(first, min(first + 16, count)))
                       .replace('0', '.').replace('1', '#'))
        out.append('')
    return '\n'.join(out)


def strings(data, dims):
    size = 1
    for d in dims:
        size *= d
    head = bytes([len(dims)]) + b''.join(d.to_bytes(2, 'little') for d in dims)
    assert data[:len(head)] == head and len(data) == len(head) + size, 'not the array of the map'
    n = dims[-1]
    body = data[len(head):].decode('latin1')
    return '\n'.join(body[i:i + n].rstrip() for i in range(0, size, n))


def program(data):
    out = []
    for number, _, line in tape.program(data):
        assert line[-1] == 13, f'line {number} has no end'
        out.append(f'{number} ' + ' | '.join(w.decode('latin1') for _, w in tape.walk(line) if isinstance(w, bytes)))
    return '\n'.join(out)


def main():
    files = [tape.load(n) for n in range(4)]
    used = [bytearray(len(f)) for f in files]
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(tape.TOP, 'tools', 'map', 'map.json')) as f:
        items = json.load(f)
    for item in items:
        data = b''
        for p in item['pieces']:
            n, at, size = p['file'] - 1, p['offset'], p['length']
            assert at + size <= len(files[n]), item['id'] + ' ends after its file'
            assert not any(used[n][at:at + size]), item['id'] + ' is on another item'
            used[n][at:at + size] = b'\1' * size
            data += files[n][at:at + size]
        kind = item['kind']
        if kind.startswith('tape'):
            continue
        text = (font(data, item['count']) if kind == 'font' else
                strings(data, item['dimensions']) if kind == 'strings' else program(data))
        with open(os.path.join(OUT, item['id'].replace('/', '-') + '.txt'), 'w') as f:
            f.write(text + '\n')
    for n, u in enumerate(used):
        at = 0
        while at < len(u):
            end = at
            while end < len(u) and u[end] == u[at]:
                end += 1
            if not u[at]:
                print(f'{tape.FILES[n]}: {at}:{end - at} in no item')
            at = end
    print(f'{len(items)} items, no error')


try:
    main()
except AssertionError as e:
    sys.exit(str(e))
