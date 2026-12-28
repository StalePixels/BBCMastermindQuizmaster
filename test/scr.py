#!/usr/bin/env python3
"""Draws the screens of a log of original.py on one sheet.

usage: test/scr.py LOG OUT.png [FIRST [COUNT]]
"""
import sys
from PIL import Image


def picture(scr):
    im = Image.new('RGB', (256, 192))
    px = im.load()
    for y in range(192):
        for c in range(32):
            b = scr[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | c]
            a = scr[6144 + (y >> 3) * 32 + c]
            on = 255 if a & 64 else 190
            ink, paper = a & 7, a >> 3 & 7
            for x in range(8):
                v = ink if b << x & 128 else paper
                px[c * 8 + x, y] = tuple(on * (v >> s & 1) for s in (1, 2, 0))
    return im


if __name__ == '__main__':
    lines = [l.split() for l in open(sys.argv[1])]
    first = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    lines = lines[first:first + int(sys.argv[4]) if len(sys.argv) > 4 else None]
    across = 4
    sheet = Image.new('RGB', (across * 260, (len(lines) + across - 1) // across * 196), (90, 90, 90))
    for n, l in enumerate(lines):
        sheet.paste(picture(bytes.fromhex(l[-1])), (n % across * 260, n // across * 196))
    sheet.save(sys.argv[2])
