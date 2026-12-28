/* The screen's start: the tiles, the inks, the key cap and the pictures. It
 * runs once. */
#include <string.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "layer2/layer2.h"
#include "palette/palette.h"
#include "sprite/sprite.h"
#include "tilemap/tilemap.h"
#include "spooge.h"
#include "game/ui.h"
#include "setup/inks.h"

/* --- tiles -----------------------------------------------------------------*/

/* A tile from 8 bytes. A set pixel has the number of its row, 1 to 8, so an
 * ink is a ramp from the top to the bottom. 9 is the shadow, down and right. */
static void tile(uint8_t n, const uint8_t *from, uint8_t flip)
{
    uint8_t *to = SP_PTR(TMAP_DEFS) + n * 32U;
    uint8_t y, x, bits, above = 0, two, half;

    for (y = 1; y != 9; ++y) {
        bits = *from++ ^ flip;
        for (x = 0; x != 4; ++x) {
            two = 0;
            for (half = 0; half != 2; ++half) {
                two <<= 4;
                if (bits & 0x80)
                    two |= y;
                else if (above & 0x80)
                    two |= 9;
                bits <<= 1;
                above <<= 1;
            }
            *to++ = two;
        }
        above = (from[-1] ^ flip) >> 1;
    }
}

static uint8_t shape[8];

static void tiles_init(void)
{
    uint8_t n, y, bits, line;

    /* The ROM's characters, in the text form first, in the file buffer. */
    sp_font_rom_copy(SP_PTR(FILE_BUF));
    memset(SP_PTR(TMAP_DEFS), 0, 0x2000);
    for (n = 33; n != 128; ++n)
        tile(n, SP_PTR(FILE_BUF) + n * 8, 0);
    /* Bits 0 to 3 of a block graphic: top right, top left, bottom right,
     * bottom left. */
    for (n = 0; n != 16; ++n) {
        bits = n;
        for (y = 0; y != 8; ++y) {
            if (y == 4)
                bits >>= 2;
            line = 0;
            if (bits & 1)
                line = 0x0F;
            if (bits & 2)
                line |= 0xF0;
            shape[y] = line;
        }
        tile(128 + n, shape, 0);
    }
    for (n = 0; n != 21; ++n) {
        text_read(AT_CHARS + n * 8, shape, 8);
        if (n == 20)
            shape[7] = 0;               /* the block on the tape is a byte short */
        tile(144 + n, shape, 0);
        if (n < 2)
            tile(T_INVERSE + n, shape, 0xFF);
    }
    numbers(E9520_DATA, shape, 8);
    tile(T_SIGN, shape, 0);
    for (n = 48; n != 128; ++n) {
        text_read(AT_MCHARS + (n - 32) * 8, shape, 8);
        tile(128 + n, shape, 0);
    }
}

void *screen_init(void)
{
    uint8_t row;

    ZXN_WRITE_REG(REG_ULA_CONTROL, 0x80);               /* the ULA screen off */
    ZXN_WRITE_REG(REG_FALLBACK_COLOR, 0);
    ZXN_WRITE_REG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, 0);
    sp_l2_mode_set(SP_L2_MODE_320, 0);
    sp_l2_320_clip_set(0, 319, 0, 255);
    load_palette(SET_VIEWS, RPC_SELECT_LAYER_2_PALETTE_0);
    views_load(V_TITLE, 1);
    sp_l2_bank_set(view_banks[V_TITLE]);
    sp_l2_show();

    sp_pal_8bit_load(RPC_SELECT_TILEMAP_PALETTE_0, 0, inks, 0);
    sp_pal_8bit_load(RPC_SELECT_SPRITES_PALETTE_0, 0, cap_colours, 16);
    sp_spr_transparency_set(0);
    sp_spr_4bpp_pattern_upload(0, 3, cap_patterns);
    sp_spr_hide_all(0, 0);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_SPRITES_OVER_BORDER | RSLS_LAYER_PRIORITY_USL);
    tiles_init();
    sp_tmap_transparency_set(0);
    sp_tmap_setup(SP_PTR(TMAP_MAP), TMAP_MAP >> 8, TMAP_DEFS >> 8, 0, 0);
    for (row = 0; row != SP_TMAP_ROWS; ++row)
        sp_tmap_blank(row, 0, 40, ' ', 0);
    ZXN_WRITE_REG(REG_TILEMAP_CONTROL, RTC_ENABLE_TILEMAP);
    views_load(V_STUDIO, VIEWS - 1);
    return 0;
}
