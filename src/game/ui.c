/* The screen, the keys and the time, on the Next. */
#include <input.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "layer2/layer2.h"
#include "palette/palette.h"
#include "sprite/sprite.h"
#include "tilemap/tilemap.h"
#include "spooge.h"
#include "game/ui.h"
#include "game/tick.h"

#define TOP           4         /* the original's screen in the tilemap */
#define LEFT          4

uint8_t ink, ink_base, ink_type;
uint16_t game_clock;

const uint8_t view_banks[VIEWS] = { 9, 24, 29, 34, 39 };

/* --- text ------------------------------------------------------------------*/

static uint8_t *cell(uint8_t row, uint8_t col)
{
    return SP_PTR(TMAP_MAP) + ((uint16_t)(row + TOP) * 40 + col + LEFT) * 2;
}

static uint8_t *cursor;         /* its cell, or 0 */

void put_char(uint8_t row, uint8_t col, uint8_t c, uint8_t with)
{
    uint8_t *p;

    while (col >= COLS) {
        col -= COLS;
        ++row;
    }
    if (row >= ROWS)
        return;
    p = cell(row, col);
    p[0] = c;
    p[1] = with << 4;
    if (with == INK_CURSOR)
        cursor = p;
    else if (cursor == p)
        cursor = 0;
}

void put_n(uint8_t row, uint8_t col, const char *text, uint8_t len)
{
    uint8_t c, inverse = 0;

    while (len--) {
        c = *text++;
        if (c >= 16 && c <= 21) {       /* a colour code and its value */
            if (c == 20)
                inverse = *text;
            ++text;
            if (len)
                --len;
            continue;
        }
        if (inverse && (c == 144 || c == 145))
            c += T_INVERSE - 144;
        put_char(row, col++, c, ink);
    }
}

void put(uint8_t row, uint8_t col, const char *text)
{
    /* A colour value can be 0, so the length is not always that of the string:
     * lit ends its texts with more than one 0, and counts are in lit_len. */
    put_n(row, col, text, text_len(text));
}

void clear_to(uint8_t first, uint8_t last, uint8_t cols)
{
    for (; first <= last; ++first)
        sp_tmap_blank(first + TOP, LEFT, cols, ' ', 0);
    cursor = 0;
}

void clear(uint8_t first, uint8_t last)
{
    clear_to(first, last, COLS);
}

/* --- the pictures ----------------------------------------------------------*/

void view(uint8_t v)
{
    sp_scanline_wait(224);              /* the first line below the picture */
    sp_l2_bank_set(view_banks[v]);
    keycap(0);
    clear(0, ROWS - 1);
    ink_base = v == V_CARD ? INK_CARD : INK_TEXT;
    ink_type = v == V_CARD ? INK_CARD_TYPE : INK_INPUT;
    ink = ink_base;
}

void keycap(uint8_t on)
{
    uint8_t n;

    if (!on) {
        sp_spr_hide_all(0, 0);
        return;
    }
    for (n = 0; n != 4; ++n)
        sp_spr_attr5_set(n, 140 + n * 16, 171, n == 0 ? 0 : n == 3 ? 2 : 1, SP_SPR_VISIBLE, SP_SPR_4BPP);
}

/* L30: the four rows of the name on the loading screen. Its other characters
 * are the wall around it, which is in the picture. */
void screen_logo(void)
{
    static uint8_t line[L30_SIZE];
    uint8_t n, c, color = 0;
    uint8_t at = 0;

    text_read(L30_AT, line, L30_SIZE);
    for (n = 0; n != L30_SIZE; ++n) {
        c = line[n];
        if (c >= 16 && c <= 21) {
            ++n;
            if (c == 16)
                color = line[n];
            continue;
        }
        if (color == 7 && c != ' ')
            put_char(3 + (at >> 5), at & 31, c < 128 ? c + 128 : c, INK_LOGO);
        ++at;
    }
}

/* --- time ------------------------------------------------------------------*/

static uint8_t part;            /* of a step, in sixths, at 60 Hz */

static void break_check(void)
{
    if ((z80_inp(0xFEFE) & 1) || (z80_inp(0x7FFE) & 1))
        return;
    while (!(z80_inp(0x7FFE) & 1))
        ;
    cursor = 0;
    home();
}

/* Waits for the next frame. Returns 1 when it starts a step. */
uint8_t tick(void)
{
    sp_frame_wait(1);
    if (sp_video_is_60hz()) {
        part += 5;
        if (part < 6)
            return 0;
        part -= 6;
    }
    return 1;
}

void steps_wait(uint16_t steps)
{
    while (steps)
        if (tick()) {
            ++game_clock;
            --steps;
            break_check();
        }
}

/* --- keys ------------------------------------------------------------------*/

#define REPEAT_FIRST  25        /* steps before a held key repeats */
#define REPEAT_NEXT   4
#define BLINK         16

uint8_t waiting;                /* 1: no key is down, and the next one counts */
static uint8_t key_last;
static uint8_t key_steps;

uint8_t key_wait(void)
{
    uint8_t k, shown = 0;

    for (;;) {
        if (!tick())
            continue;
        ++game_clock;
        break_check();
        if (cursor) {
            ++shown;
            *cursor = (shown & BLINK) ? ' ' : T_BLOCK;
        }
        k = (uint8_t)in_inkey();
        if (k >= 'a' && k <= 'z')
            k -= 'a' - 'A';
        waiting = !k;
        if (k == key_last) {
            if (!k || --key_steps)
                continue;
            key_steps = REPEAT_NEXT;
        } else {
            key_last = k;
            key_steps = REPEAT_FIRST;
            if (!k)
                continue;
        }
        waiting = 0;
        return k;
    }
}

/* A held key does not count: each page needs a press of its own. */
void space_wait(void)
{
    while (key_wait() != ' ' || key_steps != REPEAT_FIRST)
        ;
}
