/* The beeps, on a square wave of the first AY chip. The game stops for a
 * sound, and its clock too, as in the original. */
#include <arch/zxn.h>
#include <z80.h>

#include "game/ui.h"
#include "game/tick.h"

#define TUNE_NUMBERS  13

/* 1773400 / 16 / frequency, for the notes of one octave from middle C. */
static const uint16_t periods[12] = {
    424, 400, 377, 356, 336, 317, 300, 283, 267, 252, 238, 224
};

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

static void hold(uint8_t steps)
{
    while (steps)
        steps -= tick();
}

/* A note as BEEP has it: tenths of a second, semitones above middle C. The
 * last step is silent, so that two equal notes are two. */
static void note(uint8_t steps, uint8_t pitch)
{
    uint16_t period = periods[pitch % 12];

    while (pitch >= 12) {
        period >>= 1;
        pitch -= 12;
    }
    z80_outp(0xFFFD, 0xFF);             /* the first chip, left and right */
    ay(0, (uint8_t)period);
    ay(1, period >> 8);
    ay(7, 0x3E);
    ay(8, 13);
    hold(steps - 1);
    ay(8, 0);
    hold(1);
}

void beep(uint8_t n)
{
    while (n--)
        note(13, 15);
}

/* Four notes, a rest, two notes. */
void tune(uint16_t place)
{
    uint8_t n[TUNE_NUMBERS], i;

    numbers(place, n, TUNE_NUMBERS);
    for (i = 0; i != 8; i += 2)
        note(n[i] * 5, n[i + 1]);
    hold(n[8]);
    note(n[9] * 5, n[10]);
    note(n[11] * 5, n[12]);
}
