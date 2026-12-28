/* What the quiz and the editor do in the same way. The line numbers are those
 * of the two BASIC programs: G is the quiz, E the editor. */
#include <stdlib.h>
#include <string.h>

#include "game/ui.h"

char title[22];
uint16_t pause;

char answer[Q_LEN + 1];
uint8_t answer_len;
uint8_t ask_row, ask_col;
uint8_t top;
uint8_t clear_hint;

/* The question that is being typed: the line of the screen that the cursor is
 * in, from 1, and where each line starts in the answer, less 1. */
static uint8_t in_question;
static uint8_t line_no;
static uint8_t line_start[8];
static uint8_t count;           /* CN: the number of the next key */
static uint8_t length;

void rest(void)
{
    steps_wait(pause);
}

uint8_t trimmed(const char *text, uint8_t len)
{
    while (len && text[len - 1] == ' ')
        --len;
    return len;
}

void name_make(char *name, const char *from, uint8_t len)
{
    uint8_t n;

    for (n = 0; n != NAME_LEN && n != len && from[n] != ' '; ++n)
        name[n] = from[n];
    name[n] = 0;
}

void number_add(char *text, uint16_t n)
{
    utoa(n, text + strlen(text), 10);
}

void centre(uint8_t row, const char *text)
{
    uint8_t len = trimmed(text, strlen(text));

    put(row, (uint8_t)(31 - len) >> 1, text);
}

/* G2 and E8210. A word of more than a line breaks in an odd place, as in the
 * original. */
uint8_t wrap(const char *text, uint8_t row, uint8_t width)
{
    uint8_t last = trimmed(text, strlen(text));
    uint8_t from = 1, z, n;

    while (from + width <= last) {
        n = from;
        for (z = from + width; z >= from; --z)
            if (text[z - 1] == ' ') {
                n = z - from;
                break;
            }
        if (from + n > last)
            break;
        put_n(row++, 1, text + from - 1, n + 1);
        from += n + 1;
    }
    put_n(row++, 1, text + from - 1, last - from + 1);
    return row;
}

static uint8_t accepts(uint8_t kind, uint8_t k)
{
    switch (kind) {
    case K_ANY:
        return k >= 32 && k <= 122;
    case K_WORD:
        return k >= 33 && k <= 122;
    case K_YES_NO_QUIT:
        if (k == 'Q')
            return 1;
        /* fall through */
    case K_YES_NO:
        return k == 'Y' || k == 'N';
    case K_TO_5:
        return k >= '1' && k <= '0' + top;
    case K_DIGIT:
        return k >= '0' && k <= '9';
    }
    return 0;
}

/* E2: the line is full, so its last word goes to the next line. */
static void line_break(void)
{
    uint8_t z = answer_len, n;

    while (z > answer_len - 26 && answer[z - 1] != ' ')
        --z;
    if (z == answer_len)
        --z;
    if (z <= line_start[line_no] + 1) {
        line_start[++line_no] = answer_len;
        ++ask_row;
        ask_col = 2;
        return;
    }
    for (n = 1; n != COLS; ++n)         /* the ? stays */
        put_char(ask_row, n, ' ', 0);
    ink = ink_type;
    put_n(ask_row, 2, answer + line_start[line_no], z - line_start[line_no]);
    line_start[++line_no] = z;
    ++ask_row;
    ask_col = answer_len - z + 2;
    if (ask_row > 10)
        count = length;
    else
        put_n(ask_row, 2, answer + z, answer_len - z);
    ink = ink_base;
}

/* E9450: back to the end of the line above. */
static void line_back(void)
{
    --ask_row;
    ask_col = line_start[line_no] - line_start[line_no - 1] + 2;
    --line_no;
}

/* G500 and E7500 */
void ask(uint8_t first, uint8_t more, uint8_t len)
{
    uint8_t k, kind, level = 0;

    answer_len = 0;
    count = 1;
    length = len;
    for (;;) {
        kind = more;
        if (count == 1)
            kind = first;
        else if (count == length)
            kind = 0;
        put_char(ask_row, ask_col, T_BLOCK, INK_CURSOR);
        k = key_wait();
        if (kind == K_WORD && clear_hint && count == 1 && k != KEY_ENTER)
            clear(19, 20);
        if (accepts(kind, k)) {
            if (in_question && line_no == 6 && ask_col > 29) {
                beep(1);
                continue;
            }
            put_char(ask_row, ask_col, k, ink_type);
            answer[answer_len++] = k;
            ++count;
            if (++ask_col > 31 && in_question)
                line_break();
            continue;
        }
        if (!kind && k == KEY_ENTER)
            goto done;
        if (k != KEY_DELETE && k != KEY_ENTER) {
            beep(1);
            /* The original's GO SUB here gives each such beep a turn of its own
             * at the end of the input. Only a question shows it. */
            if (level != 255)
                ++level;
            continue;
        }
again:
        if (kind == K_WORD && k == KEY_ENTER)
            goto done;
        if (in_question && line_no > 1 && (ask_col < 3 || ask_col > 31))
            line_back();
        if (count == 1 || (in_question && ask_col < 3)) {
            beep(1);
            continue;
        }
        if (k == KEY_DELETE) {
            put_char(ask_row, ask_col, ' ', 0);
            --ask_col;
            --count;
            --answer_len;
            continue;
        }
done:
        put_char(ask_row, ask_col, ' ', 0);
        if (!in_question || !level)
            break;
        --level;
        k = KEY_ENTER;
        goto again;
    }
    answer[answer_len] = 0;
}

void ask_question(void)
{
    memset(line_start, 0, sizeof(line_start));
    line_no = 1;
    in_question = 1;
    ask(K_WORD, K_ANY, 155);
    in_question = 0;
}

/* G9800 and E9400 */
void press_space(void)
{
    ink = ink_base == INK_TEXT ? INK_PROMPT : INK_CARD_HEAD;
    put(18, 8, lit(G9800_0));
    keycap(1);
    ink = INK_KEY;
    put(18, 14, lit(G9800_1));
    ink = ink_base;
    space_wait();
    keycap(0);
}

/* The quizzes that the player can name, in place of the tapes on the table. */
void tapes_show(uint8_t row)
{
    uint8_t i, n = tapes_find();
    uint8_t keep = ink;

    ink = INK_DIM;
    for (i = 0; i != n; ++i)
        put(row + i / 3, 3 + i % 3 * 10, tapes[i]);
    ink = keep;
}
