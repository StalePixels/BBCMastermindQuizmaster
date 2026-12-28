/* The texts and the quiz in RAM, for code in any bank. These map MMU7 and put
 * it back. */
#include <string.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "mm.h"

char q_buf[Q_LEN + 1];
char a_buf[2][A_LEN + 1];

static void far_copy(uint8_t page, uint16_t offset, char *ram, uint16_t len, uint8_t out)
{
    uint8_t old = sp_mmu_slot_get(7);
    uint16_t n;
    char *p;

    page += offset >> 13;
    offset &= 0x1FFF;
    while (len) {
        n = 0x2000 - offset;
        if (n > len)
            n = len;
        sp_mmu_slot_map(7, page++);
        p = (char *)SP_PTR(0xE000) + offset;
        if (out)
            memcpy(p, ram, n);
        else
            memcpy(ram, p, n);
        ram += n;
        len -= n;
        offset = 0;
    }
    sp_mmu_slot_map(7, old);
}

void text_read(uint16_t offset, void *dst, uint16_t len)
{
    far_copy(PAGE_TEXT, offset, dst, len, 0);
}

void q_read(uint8_t n)
{
    --n;
    far_copy(PAGE_Q, n * (uint16_t)Q_LEN, q_buf, Q_LEN, 0);
    far_copy(PAGE_A, n * (uint16_t)(2 * A_LEN), a_buf[0], A_LEN, 0);
    far_copy(PAGE_A, n * (uint16_t)(2 * A_LEN) + A_LEN, a_buf[1], A_LEN, 0);
}

void q_write(uint8_t n)
{
    --n;
    far_copy(PAGE_Q, n * (uint16_t)Q_LEN, q_buf, Q_LEN, 1);
    far_copy(PAGE_A, n * (uint16_t)(2 * A_LEN), a_buf[0], A_LEN, 1);
    far_copy(PAGE_A, n * (uint16_t)(2 * A_LEN) + A_LEN, a_buf[1], A_LEN, 1);
}

void q_clear(uint8_t n)
{
    memset(q_buf, ' ', Q_LEN);
    memset(a_buf[0], ' ', A_LEN);
    memset(a_buf[1], ' ', A_LEN);
    q_write(n);
}

uint8_t q_used(uint8_t n)
{
    char c[3];

    far_copy(PAGE_Q, (n - 1) * (uint16_t)Q_LEN, c, 3, 0);
    return c[0] != ' ' || c[1] != ' ' || c[2] != ' ';
}
