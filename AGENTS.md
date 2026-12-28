# BBCMastermindQuizmaster

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/BBCMastermindQuizmaster.nex`. `make release` builds `build/release/BBCMastermindQuizmaster.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use; `src/spooge.h` has the ones below.

## This game

Two BASIC programs became C with the same rules: the quiz and the editor. `docs/map.md` describes them. A comment such as `G4100` or `E2500` names the BASIC line that the code is from.

| File | What it does |
|---|---|
| `src/main.c` | start-up, and the originals' texts from the card to RAM |
| `src/mm.h` | the page plan, and what every part shares |
| `src/store.c` | the texts and the quiz in RAM, for code in any bank |
| `src/files.c` | the pictures in the NEX, the data tapes, `NAME.TAP`, `PRINTER.TXT` |
| `src/game/` | main memory, for both programs: `start.c` the start screen, `common.c` the input line and the text wrap, `ui.c` screen, keys and time, `sound.c`, `lit.c` the texts |
| `src/quiz/` | bank `quiz`: the quiz |
| `src/editor/` | bank `editor`: the editor |
| `src/setup/` | page `setup`: tiles, inks and pictures. It runs once |

`src/files.c` and `src/store.c` change MMU7, and `start.c` calls both banks, so they are in main memory.

**Texts.** No text of the originals is in the source. `lit(G4040_0)` reads string 0 of line 4040 from the player's file. `src/game/lits.h` has the places, and `tools/map/lits.py` writes it. `tools/map/lits.py -l` lists the texts with their names. Numbers that belong to the originals, such as the notes and the digits of the score, come through `numbers`.

**Screen.** The original's 32 x 24 characters are the middle of the 40 x 32 tilemap, in 4-bit tiles over a 320 x 256 Layer 2 picture. A clear cell shows the picture, so `clear` and `view` draw nothing. The five pictures stay in RAM, and `view` changes the Layer 2 bank. An ink is a palette of the tilemap: a ramp over the rows of a character, and a shadow. `tools/art/paint.py` paints the pictures, the inks and the key cap; it needs Pillow. All of them share one palette. The four sprites are the key cap behind the word at row 18.

There is nothing that moves, so there is no frame rate to keep.

**Pictures of the originals.** Their only bitmaps are characters. The tiles are made from them at the start, so there are no masks.

**Time.** Interrupts are off. `tick` waits for a frame and counts fiftieths of a second at 50 and at 60 Hz. `game_clock` stands still during a sound.

**Keys.** A held key repeats, and never counts for a SPACE that turns a page. BREAK goes to the start screen with `longjmp`, from `steps_wait` and `key_wait`.

**Rules for a change**

- Keep what a screen says, and where, as the original has it. `test/compare.py` compares every screen with the running original.
- The program's own texts are few: the error when a quiz is not there, and the one when the card is full.
- `data/views.bin` goes in the NEX between the program and SPO/OGE's data, and `views_load` counts back from there. With another number of pictures, change `VIEWS`.
