/* Texts and numbers of the originals. */
#include "game/ui.h"
#include "game/tick.h"

#define TEXTS         2
#define TEXT_MAX      40

static char texts[TEXTS][TEXT_MAX + 1];
static uint8_t sizes[TEXTS];
static uint8_t next;

char *lit(uint16_t off, uint8_t len)
{
    char *p;

    next ^= 1;
    p = texts[next];
    text_read(off, p, len);
    p[len] = 0;
    sizes[next] = len;
    return p;
}

/* A text of lit can have a 0 in it, the value of a colour code. */
uint8_t text_len(const char *text)
{
    const char *p = text;

    if (text == texts[0])
        return sizes[0];
    if (text == texts[1])
        return sizes[1];
    while (*p)
        ++p;
    return p - text;
}

/* BASIC keeps a number as its digits, the byte 14 and five more bytes. A line
 * ends with 13 and four bytes of the next line come before its tokens. */
void numbers(uint16_t off, uint8_t *out, uint8_t n)
{
    uint8_t c, value = 0, digits = 0;

    while (n) {
        text_read(off++, &c, 1);
        if (c >= '0' && c <= '9') {
            value = value * 10 + c - '0';
            digits = 1;
        } else if (c == 14) {
            off += 5;
        }
        if ((c < '0' || c > '9') && c != '.' && digits) {
            *out++ = value;
            value = 0;
            digits = 0;
            --n;
        }
    }
}
