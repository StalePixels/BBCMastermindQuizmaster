/* The start of the game: the original's loading screen, where the player takes
 * the quiz or the editor. */
#include <setjmp.h>
#include <string.h>

#include "mem/mem.h"
#include "game/ui.h"

static jmp_buf start;

void home(void)
{
    longjmp(start, 1);
}

static void choose(void)
{
    uint8_t k;
    char *p;

    view(V_TITLE);
    screen_logo();
    ink = INK_TITLE;
    put(10, 2, lit(M120_0));
    ink = INK_TEXT;
    put(14, 4, lit(M140_0));
    put(16, 4, lit(M140_1));
    ink = INK_INPUT;
    put(14, 1, "1");
    put(16, 1, "2");
    ink = INK_TEXT;
    put(10, 24, lit(M170_0));
    put(12, 22, lit(M170_1));
    put(14, 23, lit(M170_2));
    ink = INK_DIM;
    p = lit(M190_0);
    p[2] = (char)T_SIGN;
    put(20, 22, p);
    do {
        k = key_wait();
    } while (k != '1' && k != '2');
    if (k == '1')
        sp_far16(quiz, SP_BANK16(BANK_QUIZ));
    else
        sp_far16(editor, SP_BANK16(BANK_EDITOR));
}

void game_run(void)
{
    sp_far8(screen_init, PAGE_SETUP);
    setjmp(start);
    keycap(0);
    clear_hint = 0;
    for (;;)
        choose();
}
