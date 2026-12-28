/* ui.h, store and files on your computer: the quiz and the editor run with a
 * list of keys, and each wait for a key writes the 24 rows of text.
 *
 * usage: host game|editor KEYS LOG [ORIGINALS]
 *
 * KEYS has one key to a line, and then two times of a round. A line of the log is
 * KEY, the key, the time in fiftieths of a second and the 768 characters in
 * hexadecimal. The questions come in the order of the tape.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/ui.h"

uint8_t ink, ink_base, ink_type;
uint16_t game_clock;
char q_buf[Q_LEN + 1], a_buf[2][A_LEN + 1];
char tapes[TAPES_MAX][NAME_LEN + 1];

static unsigned char grid[ROWS][COLS];
static unsigned char text[65536], q[Q_SIZE], a[A_SIZE];
static FILE *keys, *out;
static long time_now;
static const char *folder = "original";
extern uint8_t order[];
extern uint16_t round_start;
static long next_time = -1;

static void part(const char *name, long pos, long len, unsigned char *to)
{
    char path[1024];
    FILE *f;

    snprintf(path, sizeof(path), "%s/%s", folder, name);
    f = fopen(path, "rb");
    if (!f || fseek(f, pos, SEEK_SET) || fread(to, 1, len, f) != (size_t)len) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(2);
    }
    fclose(f);
}

void put_char(uint8_t row, uint8_t col, uint8_t c, uint8_t with)
{
    row += col / COLS;
    col %= COLS;
    if (row < ROWS)
        grid[row][col] = with == INK_CURSOR ? ' ' : c;
}

void put_n(uint8_t row, uint8_t col, const char *s, uint8_t len)
{
    while (len--) {
        uint8_t c = *s++;
        if (c >= 16 && c <= 21) {
            ++s;
            if (len)
                --len;
        } else {
            put_char(row, col++, c, 0);
        }
    }
}

uint8_t text_len(const char *s);

void put(uint8_t row, uint8_t col, const char *s) { put_n(row, col, s, text_len(s)); }

void clear_to(uint8_t first, uint8_t last, uint8_t cols)
{
    for (; first <= last; ++first)
        memset(grid[first], ' ', cols);
}

void clear(uint8_t first, uint8_t last) { clear_to(first, last, COLS); }
void view(uint8_t v)
{
    clear(0, ROWS - 1);
    ink_base = v == V_CARD ? INK_CARD : INK_TEXT;
}
void keycap(uint8_t on) { (void)on; }
void home(void) { exit(3); }
void text_read(uint16_t off, void *dst, uint16_t len) { memcpy(dst, text + off, len); }

void steps_wait(uint16_t steps) { time_now += steps; game_clock += steps; }
void beep(uint8_t n) { time_now += 13 * n; }
void tune(uint16_t place) { (void)place; time_now += 195; }

static void dump(const char *tag)
{
    fprintf(out, "%s %ld ", tag, time_now);
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            fprintf(out, "%02x", grid[r][c]);
    fputc('\n', out);
}

uint8_t key_wait(void)
{
    static const struct { const char *name; uint8_t key; } names[] = {
        { "ENTER", 13 }, { "DELETE", 12 }, { "SPACE", ' ' } };
    char line[64], tag[80];
    static int first = 1;

    if (first)
        for (int i = 0; i < QUESTIONS; ++i)
            order[i] = i + 1;
    first = 0;
    if (!fgets(line, sizeof(line), keys)) {
        dump("END");
        fclose(out);
        exit(0);
    }
    line[strcspn(line, "\n")] = 0;
    /* Two numbers: the time of the round after this key, and at the next
     * question. */
    if (strchr(line, '\t')) {
        char *p = strchr(line, '\t');
        *p++ = 0;
        game_clock = round_start + (uint16_t)strtol(p, &p, 10);
        next_time = strtol(p, 0, 10);
    }
    snprintf(tag, sizeof(tag), "KEY %s", line);
    dump(tag);
    for (int i = 0; i < 3; ++i)
        if (!strcmp(line, names[i].name))
            return names[i].key;
    return line[0];
}

void space_wait(void)
{
    while (key_wait() != ' ')
        ;
}

/* --- the quiz ---------------------------------------------------------------*/

void q_read(uint8_t n)
{
    if (next_time >= 0)
        game_clock = round_start + next_time;
    --n;
    memcpy(q_buf, q + n * Q_LEN, Q_LEN);
    memcpy(a_buf[0], a + n * 2 * A_LEN, A_LEN);
    memcpy(a_buf[1], a + n * 2 * A_LEN + A_LEN, A_LEN);
}

void q_write(uint8_t n)
{
    --n;
    memcpy(q + n * Q_LEN, q_buf, Q_LEN);
    memcpy(a + n * 2 * A_LEN, a_buf[0], A_LEN);
    memcpy(a + n * 2 * A_LEN + A_LEN, a_buf[1], A_LEN);
}

void q_clear(uint8_t n)
{
    memset(q + (n - 1) * Q_LEN, ' ', Q_LEN);
    memset(a + (n - 1) * 2 * A_LEN, ' ', 2 * A_LEN);
}

uint8_t q_used(uint8_t n) { return memcmp(q + (n - 1) * Q_LEN, "   ", 3) != 0; }

/* The screens of the originals have no list of quizzes, so it is empty, unless
 * the environment has HOST_TAPES. */
static char saved[NAME_LEN + 1];

uint8_t tapes_find(void)
{
    if (!getenv("HOST_TAPES"))
        return 0;
    strcpy(tapes[0], "FILMS");
    strcpy(tapes[1], "GENERAL");
    strcpy(tapes[2], "SPORT");
    strcpy(tapes[3], saved);
    return saved[0] ? 4 : 3;
}

uint8_t quiz_load(const char *name)
{
    static const char *const files[] = { "BBC Mastermind - Data - Side A.tzx", "BBC Mastermind - Data - Side B.tzx" };
    static int side;
    int second = !strcmp(name, "GENERAL");

    if (saved[0] && !strcmp(name, saved)) {
        FILE *f = fopen("saved.bin", "rb");
        size_t n = fread(q, 1, Q_SIZE, f) + fread(a, 1, A_SIZE, f);
        fclose(f);
        return n == Q_SIZE + A_SIZE;
    }
    if (!strcmp(name, "FILMS"))
        side = 0;
    else if (!strcmp(name, "SPORT"))
        side = 1;
    else if (!second)
        return 0;
    part(files[side], second ? 22149 : 75, Q_SIZE, q);
    part(files[side], second ? 38187 : 16113, A_SIZE, a);
    return 1;
}

uint8_t quiz_save(const char *name)
{
    FILE *f = fopen("saved.bin", "wb");
    strcpy(saved, name);
    fwrite(q, 1, Q_SIZE, f);
    fwrite(a, 1, A_SIZE, f);
    fclose(f);
    return 1;
}

static FILE *printer;
void print_open(void) { printer = fopen("printer.txt", "a"); }
void print_line(uint8_t col, const char *s) { fprintf(printer, "%*s%s\n", col, "", s); }
void print_close(void) { fclose(printer); }

int main(int argc, char **argv)
{
    if (argc < 4)
        return 2;
    keys = fopen(argv[2], "r");
    out = fopen(argv[3], "w");
    if (!keys || !out)
        return 2;
    if (argc > 4)
        folder = argv[4];
    memset(grid, ' ', sizeof(grid));
    memset(q, ' ', sizeof(q));
    memset(a, ' ', sizeof(a));
    part("BBC Mastermind.tzx", 2461, 17482, text);
    part("BBC Mastermind Quizmaster.tzx", 2413, 13832, text + 17482);
    part("BBC Mastermind.tzx", 2263, 167, text + AT_CHARS);
    if (argv[1][0] == 'g')
        quiz();
    else
        editor();
    dump("STOP");
    fclose(out);
    return 0;
}

/* z88dk has it in stdlib.h. */
char *utoa(unsigned int n, char *s, int base)
{
    (void)base;
    snprintf(s, 6, "%u", n);
    return s;
}
