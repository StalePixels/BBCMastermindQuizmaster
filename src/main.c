/* BBC Mastermind and Quizmaster: start-up. Interrupts stay off. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "mm.h"
#include "game/lits.h"

/* The two programs, their loaders and the two character sets, end to end in
 * the order of TEXT in tools/map/tape.py. */
static const struct {
    uint8_t file;
    uint16_t pos;
    uint16_t len;
} parts[] = {
    { 0, 2461, 17482 }, { 3, 2413, 13832 }, { 0, 70, 1363 }, { 3, 199, 1384 },
    { 0, 1464, 768 }, { 0, 2263, 167 }
};

static orig_read_t part;

static void texts_load(void)
{
    uint16_t at = 0;
    uint8_t i;

    for (i = 0; i != sizeof(parts) / sizeof(parts[0]); ++i) {
        part.file = parts[i].file;
        part.pos = parts[i].pos;
        part.len = parts[i].len;
        part.page = PAGE_TEXT + (at >> 13);
        part.off = at & 0x1FFF;
        /* boot_run has checked the files, so only the card can fail here. */
        while (sp_far8_ptr(orig_read, &part, SPO_PAGE_DISK) != SPO_OK)
            ;
        at += parts[i].len;
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    texts_load();
    game_run();
    return 0;
}
