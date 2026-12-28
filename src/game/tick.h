/* Inside the Next's part of ui.h: the frame clock, for ui.c and sound.c. */
#ifndef TICK_H
#define TICK_H

#include <stdint.h>

uint8_t tick(void);
uint8_t text_len(const char *text);

#endif
