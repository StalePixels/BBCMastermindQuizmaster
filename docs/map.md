# The two originals

BBC Mastermind and its quiz editor, Mastermind Quizmaster, by Ivan Berg Software for Mirrorsoft, 1984. Both are BASIC programs for the 48K Spectrum. Their rules are in the lines of the programs, and their texts in the strings. `G4100` is line 4100 of the quiz and `E2500` line 2500 of the editor, here and in the comments of the C code.

`tools/map/map.json` lists every tape block with its place. `tools/map/check.py` decodes them to `build/map/`. The bytes that it names as in no item are the TZX file's own: its header, the notes about the tape, and 5 bytes in front of each block.

## The files

| File | What is on it |
|---|---|
| `BBC Mastermind.tzx` | the loader `prog1`, the characters `mchars` and `chars`, the quiz `mmind` |
| `BBC Mastermind - Data - Side A.tzx` | the quizzes FILMS and GENERAL |
| `BBC Mastermind - Data - Side B.tzx` | the quizzes SPORT and GENERAL. This GENERAL has other questions |
| `BBC Mastermind Quizmaster.tzx` | the loader `prog`, `mchars` again, the editor `mmqm` |

Nothing is packed, scrambled or protected.

**A quiz** is two character arrays, each in a tape file of its own: NAME and `Q` for `q$(100,160)`, NAME and `A` for `a$(100,2,30)`. `a$(n,1)` is the answer and `a$(n,2)` the keyword. A text has spaces to its full length. The keyword is the word NULL when only the whole answer counts. The data starts with the number of dimensions and two bytes for each, so the text starts 5 or 7 bytes into it.

**`mchars`** is a character set of 96 from code 32. The loaders print the publisher's name with it, in L30 and M30, as part of a loading screen that BASIC draws. There is no screen of 6912 bytes on the tapes.

**`chars`** is the user-defined graphics a to u, one byte short. G2100 to G2280 have the digits of the score as codes of these and of the block graphics: two characters by three, row by row. The start signal in G8601 to G8630 uses a and b, also with paper and ink exchanged.

E9520 has one more character, a P in a circle.

## Input

Both programs have one input routine, G500 and E7500. A pattern in `i$` has one digit for each key: which keys count at that place.

| Digit | Keys |
|---|---|
| 1 | codes 32 to 122 |
| 2 | Y, N |
| 3 | 1 to 4 in the quiz, 1 to 5 in the editor |
| 4 | 1 to 6 |
| 5 | codes 33 to 122, and ENTER alone for an empty input |
| 6 | 0 to 9 |
| 7 | Y, N, Q |
| 9 | ENTER only. Each pattern ends with it |

Letters become upper case. Any other key gives a beep. DELETE takes back a key, and beeps when there is none. ENTER beeps at the first place, but not with digit 5.

**A question in the editor** goes over up to six lines, rows 5 to 10, from column 2. When column 31 is full, E2 looks back up to 26 characters for a space and takes the last word to the next line. When the word is as long as the line, it breaks there. DELETE at the start of a line goes back to the end of the line above. In row 11 only ENTER and DELETE count.

E7800 calls the routine again with GO SUB after a wrong key. So after ENTER each beep of a question takes one more turn through the end of the routine. It changes only where the last space is printed.

**Text of a question** is printed by G2 and E8210 from column 1: a line has up to `ll`+1 characters and ends at a space. A longer word breaks at a place that depends on its position.

## The quiz

1. One to four contenders. Each has 100 / contenders questions in a round, rounded down.
2. One random order of the 100 questions, for the whole contest. Contender i takes the i-th part of it, in both rounds.
3. First round: each contender gives a name, an occupation that nothing uses, and a subject. The first word of the subject, 8 characters at most, is the name of the quiz. When the subject of the contender before starts with this name, the quiz in memory is used again.
4. A quiz whose last question or answer is empty is refused. So only a full quiz of 100 can be played.
5. Second round: everybody has GENERAL.

**A turn** is 120 seconds on the frame counter, which stands still during a beep. The program looks at it in two places. After an answer, too late ends the turn with four beeps. When a question is on the screen, too late gives four beeps and a note, and the contender may still answer this one.

**An answer** is without its end spaces.

- An empty answer is a pass. The first 15 are kept, and shown with their answers after the turn. From the 16th on there is a note about the limit, and they still count.
- It is right when it equals the answer up to the first two spaces. An answer without two spaces would use the length of the one before.
- It is accepted when the keyword is anywhere in it.
- A right or accepted answer gives a point.

**The order of the contenders**: more points, then fewer passes. Equal in both, they are joint, and the list has the last one first. The passes of both rounds count. "With fewer passes" shows when points were equal with somebody on the way.

Pauses are in `dl`, in fiftieths of a second, and the routine G9300. Some places use the value of the place before, so the pause after a wrong answer is 2 seconds until the first pass of the turn, and 1 second from then on.

BASIC needs about 3 seconds to draw a new question. The enhanced program does not wait for that, so a contender gets more questions in the two minutes.

## The editor

A quiz has up to 100 questions. A free place is one with three spaces at its start.

- **Add** takes the first free place. When place 100 is in use there is no room.
- **Delete, Replace, Review** start at a number and go up one by one. Delete marks the questions, and E5000 then moves the ones behind them up. Q stops, and in Delete it still removes the marked ones.
- **Print** goes from a number to the first free place.
- **Create** clears the quiz after a question, then goes to Add.
- **Save** and **Get** use the first word of the name, 8 characters at most.

## Sound

G9200 and E8500: 0.25 seconds, 15 semitones above middle C. G9400 and E8140: the tune, four notes, a rest of 30 frames, two notes. The program reads the notes from these lines.
