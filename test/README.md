# Tests

They need the originals in `original/`. Set these variables:

| Variable | What it is |
|---|---|
| `PINESY` | the Pinesy binary |
| `MM_ROM` | the ROM of the 48K Spectrum |
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the clones of the SD card |

## The rules against the originals

```
test/compare.py
test/compare.py two write
```

Plays the lists of keys in `test/lists/` in the originals, on a 48K Spectrum, and in the C code of `src/quiz` and `src/editor`, on your computer. All 24 rows of text must be the same at each key. `test/original.lua` types in the original, and `test/host/host.c` is the screen, the keys and the card for the C code.

| List | What it plays |
|---|---|
| `one` | one contender: the instructions, wrong keys, passes over the limit |
| `two` | two subjects, all kinds of answers |
| `tie` | joint winners, and the print |
| `four` | the limit of questions, the same quiz again |
| `write` | the editor: every item of its menus but Save and Get |
| `lines` | long questions, and DELETE from line to line |

`test/scr.py` draws the screens of a log of the original.

## The program on a Next

```
make
test/next/next.py
BUILD_TYPE=release test/next/next.py game
```

Types the lists in `test/next/` in the program, started from NextZXOS, and compares every screen with the same C code on your computer. It also compares `PRINTER.TXT`, and the quiz that the editor saves. With `MM_SNAPS` set to numbers of keys, the run takes snapshots there. `test/next/sheet.py` puts them on one sheet, and needs Pillow.
