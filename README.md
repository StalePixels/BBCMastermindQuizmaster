# BBC Mastermind Enhancer

A mod for the ZX Spectrum Next of two Spectrum programs that Ivan Berg Software made for Mirrorsoft in 1984: BBC Mastermind, the quiz with the black chair, and Quizmaster, the editor for quizzes of your own. Both are in one program, with 256-colour pictures, and the start screen lets you choose.

The rules, questions, texts and screens are those of the originals. The tapes are now on the SD card. The start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/question.png" width="320" height="256" alt="A right answer in the quiz"> <img src="docs/screenshots/start.png" width="320" height="256" alt="The start screen, with the black chair"> <img src="docs/screenshots/editor.png" width="320" height="256" alt="A question on its card in Quizmaster">

## Get the game

The game is on SPUN, the Next's package manager: [BBC Mastermind Enhancer](https://spun.nextbestnetwork.com/catalogue/3a6ntu). On a Next with SPUN:

```
.spun get 3a6ntu
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/3a6ntu/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/bbc_mastermind](https://www.stalepixels.com/dev/spooge/bbc_mastermind/).

## What you need

- A ZX Spectrum Next.
- WiFi for the first run, or the four tape images of the originals.

Put `BBCMastermindQuizmaster.nex` in a folder on the SD card and open it in the NextZXOS Browser. The first run downloads the four tape images and saves them beside the NEX. Later runs need no network. You can also put the files there yourself. The program checks their sizes and CRC32s at each start, and never writes over one that is on the card.

## The quiz

Press 1 on the start screen. One to four contenders each have two minutes on a subject of their own, then two minutes of general knowledge.

- The subjects are FILMS, SPORT and GENERAL, and any quiz of yours. The screen lists them. Only a quiz with all 100 questions can be played, as in the original.
- Type the answer and press ENTER. ENTER alone is a pass, and passes decide between equal scores.
- Where the program asks for a tape, press SPACE. The tapes are on the card.
- The general knowledge questions are from the side of the data tape that was used last. Each side has its own.

## Quizmaster

Press 2 on the start screen. Create a quiz, then add, delete, replace and look through its questions. Each has an answer and a keyword. An answer with the keyword anywhere in it is accepted. With no keyword, only the exact answer is right.

Save quiz writes `NAME.TAP` in the folder of the NEX. The name is the first word that you type, 8 characters at most. It is a real tape file: the originals can load it on a Spectrum. A quiz on the card goes before one of the same name on the data tapes.

## Keys

DELETE takes back a letter. BREAK goes back to the start screen at any time, and a quiz that you have not saved is then lost.

There is no printer: what the originals print goes to the end of `PRINTER.TXT`, in the folder of the NEX.

## Build it

You need git, GNU make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

The program is then `build/release/BBCMastermindQuizmaster.nex`. The build does not need the originals. [AGENTS.md](AGENTS.md) explains the code, [docs/map.md](docs/map.md) the originals, and [test/README.md](test/README.md) the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
