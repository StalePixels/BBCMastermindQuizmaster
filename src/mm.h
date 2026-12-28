/* What every part of the program shares: the page plan, the way to the texts
 * of the originals and to the quiz in RAM, and the files on the card.
 *
 * The program runs with interrupts off, at 28 MHz.
 */
#ifndef MM_H
#define MM_H

#include <stdint.h>

/* --- page plan: physical 8K pages ------------------------------------------
 *
 *  0, 1, 4, 5   main memory
 *  10           0x4000: the tilemap. 0x4A00: FILE_BUF. From 0x5B00: NextZXOS
 *  11           0x6000: the tiles
 *  18 to 27     Layer 2 picture V_TITLE, 16K banks 9 to 13
 *  28 to 30, 40 to 42   SPO/OGE (spooge.h)
 *  32, 33       16K bank 16: the quiz, CODE bank `quiz`
 *  34, 35       16K bank 17: the editor, CODE bank `editor`
 *  36           CODE page `setup`
 *  48 to 87     the other Layer 2 pictures, 16K banks 24 to 43
 *  88 to 92     the texts and characters of the originals
 *  93, 94       the questions of the quiz
 *  95           its answers and keywords
 */
#define BANK_QUIZ     16
#define BANK_EDITOR   17
#define PAGE_SETUP    36
#define PAGE_TEXT     88
#define PAGE_Q        93
#define PAGE_A        95

#define TMAP_MAP      0x4000
#define TMAP_DEFS     0x6000
#define FILE_BUF      0x4A00
#define FILE_BUF_SIZE 4096

/* The pictures: 320 x 256, all in RAM, so that a new one shows at once. */
#define V_TITLE       0
#define V_STUDIO      1
#define V_QUESTION    2
#define V_DESK        3
#define V_CARD        4
#define VIEWS         5
#define VIEW_SIZE     81920UL

/* --- the texts of the originals: lits.h has the offsets ------------------- */

void text_read(uint16_t offset, void *dst, uint16_t len);

/* --- the quiz in RAM --------------------------------------------------------
 *
 * As the original's arrays q$(100,160) and a$(100,2,30): filled with spaces to
 * their length. A question has a number from 1. `dst` and `src` are in main
 * memory or in the stack.
 */
#define QUESTIONS     100
#define Q_LEN         160
#define A_LEN         30
#define Q_SIZE        16000U
#define A_SIZE        6000U

extern char q_buf[Q_LEN + 1];           /* the question of q_read */
extern char a_buf[2][A_LEN + 1];        /* its answer and its keyword */

void q_read(uint8_t n);
void q_write(uint8_t n);                /* from the two buffers */
void q_clear(uint8_t n);
uint8_t q_used(uint8_t n);              /* the first three characters are not spaces */

/* --- quizzes on the tapes and on the card -----------------------------------
 *
 * A name has 8 characters at most. On the card a quiz is NAME.TAP, in the
 * folder of the NEX: the two tape files that the original saves. A quiz on the
 * card goes before one of the same name on the data tapes.
 */
#define NAME_LEN      8
#define TAPES_MAX     15

extern char tapes[TAPES_MAX][NAME_LEN + 1];

uint8_t tapes_find(void);               /* fills tapes, returns their number */
uint8_t quiz_load(const char *name);    /* 1: loaded. 0: there is none */
uint8_t quiz_save(const char *name);    /* 1: saved */

/* --- the printer: PRINTER.TXT in the folder of the NEX -------------------- */

void print_open(void);
void print_line(uint8_t column, const char *text);
void print_close(void);

/* --- entry point ----------------------------------------------------------- */

void game_run(void);                    /* main memory: never returns */
void views_load(uint8_t first, uint8_t n);

#endif
