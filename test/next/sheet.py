#!/usr/bin/env python3
"""Puts the snapshots of a run on one sheet, with square pixels.

usage: test/next/sheet.py FOLDER OUT.png [COLUMNS]
"""
import glob
import os
import sys

from PIL import Image

shots = sorted(glob.glob(os.path.join(sys.argv[1], 'snap', '**', '*.png'), recursive=True))
across = int(sys.argv[3]) if len(sys.argv) > 3 else 3
size = (360, 288)
sheet = Image.new('RGB', (across * (size[0] + 4), (len(shots) + across - 1) // across * (size[1] + 4)), (90, 90, 90))
for n, name in enumerate(shots):
    im = Image.open(name).convert('RGB')
    sheet.paste(im.resize((im.width // 2, im.height), Image.NEAREST), (n % across * (size[0] + 4), n // across * (size[1] + 4)))
sheet.save(sys.argv[2])
