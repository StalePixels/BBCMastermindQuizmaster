/* The screen, the keys, the time and the sound, for both programs.
 *
 * The screen is the original's 32 columns by 24 rows, in the middle of the
 * 40 x 32 tilemap. The text is in tiles over a Layer 2 picture, so a clear
 * cell shows the picture. test/host has the same functions for the computer.
 */
#ifndef UI_H
#define UI_H

#include <stdint.h>

#include "mm.h"
#include "game/lits.h"

/* The inks: palettes of the tilemap. */
#define INK_TEXT      0         /* white */
#define INK_TITLE     1         /* gold */
#define INK_PROMPT    2         /* pale blue */
#define INK_INPUT     3         /* yellow: what the player types */
#define INK_GOOD      4         /* green */
#define INK_BAD       5         /* orange */
#define INK_KEY       6         /* dark, on a key cap */
#define INK_CARD      7         /* dark blue, on a card */
#define INK_CARD_HEAD 8         /* red, on a card */
#define INK_CARD_TYPE 9         /* black, on a card */
#define INK_LOGO      10
#define INK_DIGIT     11        /* three, one for each row of the score */
#define INK_CURSOR    14
#define INK_DIM       15

#define T_BLOCK       143       /* the full block */
#define T_INVERSE     166       /* UDG a and b with paper and ink exchanged */
#define T_SIGN        165       /* the P in a circle of the editor */

/* The row for the maker's name at the start. The original has it in row 3, and
 * the board of our picture is at row 1. */
#ifndef ROW_BOARD
#define ROW_BOARD     1
#endif

#define ROWS          24
#define COLS          32

extern uint8_t ink;
extern uint8_t ink_base;                /* the text of the picture that is shown */
extern uint8_t ink_type;                /* what the player types on it */

void view(uint8_t v);                   /* shows a picture with no text on it */
void put(uint8_t row, uint8_t col, const char *text);
void put_n(uint8_t row, uint8_t col, const char *text, uint8_t len);
void put_char(uint8_t row, uint8_t col, uint8_t c, uint8_t with);
void clear(uint8_t first, uint8_t last);            /* rows */
void clear_to(uint8_t first, uint8_t last, uint8_t cols);
void centre(uint8_t row, const char *text);
void keycap(uint8_t on);                /* behind the word at row 18, column 14 */

/* A text of the originals: `off, len` is one name of lits.h. It is valid until
 * the call after the next one. */
char *lit(uint16_t off, uint8_t len);

/* n numbers from a list of the originals, such as a DATA line. A number with a
 * decimal point counts in tenths. */
void numbers(uint16_t off, uint8_t *out, uint8_t n);

/* Time counts in fiftieths of a second. The clock stands still during a sound,
 * as the original's does. */
extern uint16_t game_clock;
void steps_wait(uint16_t steps);

/* A right answer stays on the screen this long. In the original it is the time
 * that BASIC takes to draw the score. */
#define SCORE_TIME    40

#define KEY_DELETE    12
#define KEY_ENTER     13

uint8_t key_wait(void);                 /* the next key, letters in upper case */
void space_wait(void);

void beep(uint8_t n);                   /* the short beep, n times */
void tune(uint16_t place);

/* BREAK goes back to the start from any wait. */
void home(void);

extern const uint8_t view_banks[VIEWS];
void screen_logo(void);                 /* the name on the loading screen */

/* Page setup: once. */
void *screen_init(void);

/* --- the two programs --------------------------------------------------- */

void *quiz(void);                       /* bank quiz */
void *editor(void);                     /* bank editor */

/* --- what both of them do ------------------------------------------------ */

extern char title[22];                  /* of the program, at the top */
extern uint16_t pause;                  /* the original's DL: steps of a rest */
void rest(void);

/* Text in lines of 31 characters at most, broken at spaces: rows from `row`,
 * column 1. `width` is the original's LL. Returns the row after the last. */
uint8_t wrap(const char *text, uint8_t row, uint8_t width);

/* The input line at row, col: answer has what was typed. The first character
 * is of the kind `first`, the ones after it of the kind `more`, and `len`
 * counts them and the ENTER at the end. */
#define K_ANY         1         /* a character */
#define K_YES_NO      2
#define K_TO_5        3         /* 1 to `top` */
#define K_WORD        5         /* a character that is no space, or ENTER alone */
#define K_DIGIT       6
#define K_YES_NO_QUIT 7

extern char answer[Q_LEN + 1];
extern uint8_t answer_len;
extern uint8_t ask_row, ask_col;
extern uint8_t top;
extern uint8_t clear_hint;              /* the first key clears rows 19 and 20 */
void ask(uint8_t first, uint8_t more, uint8_t len);
void ask_question(void);                /* the editor's: up to six lines */

void press_space(void);                 /* the word, and the wait */
void tapes_show(uint8_t row);
uint8_t trimmed(const char *text, uint8_t len);     /* its length without end spaces */
void name_make(char *name, const char *from, uint8_t len);
void number_add(char *text, uint16_t n);

#endif
