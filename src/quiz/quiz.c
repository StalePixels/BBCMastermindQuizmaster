/* BBC Mastermind: the quiz. A comment such as G4100 is the line of the
 * original's BASIC program that the code is from. */
#include <stdlib.h>
#include <string.h>

#include "game/ui.h"

#define PLAYERS       4
#define NAME_WIDTH    25        /* names and subjects have spaces to this length */
#define PASSES        15
#define TIME          6000      /* two minutes in fiftieths of a second */

static char names[PLAYERS][NAME_WIDTH + 1];
static char subjects[PLAYERS][NAME_WIDTH + 1];
static uint8_t score[PLAYERS][2];       /* points, passes */
static uint8_t players;
static uint8_t share;                   /* questions for each player in a round */
static uint8_t round;
uint8_t order[QUESTIONS];               /* the questions in the order of the game */
static uint8_t digits[10][6];
static uint8_t winner;
static char champions[PLAYERS + 1];     /* G$: their numbers */
static uint8_t answer_size;             /* G9 */
uint16_t round_start;                   /* on the game clock */
static char text[64];

static char *join(const char *b)
{
    return strcat(text, b);
}

static void begin(const char *a)
{
    strcpy(text, a);
}

/* " POINT" or " POINTS", and the same for passes. */
static void count_text(uint8_t n, const char *what, const char *end)
{
    number_add(text, n);
    join(what);
    if (n != 1)
        join(end);
}

/* G6600 */
static void studio(void)
{
    view(V_STUDIO);
    ink = INK_TITLE;
    centre(1, title);
    ink = INK_TEXT;
}

/* G9000 */
static void welcome(void)
{
    view(V_STUDIO);
    ink = INK_PROMPT;
    put(ROW_BOARD, 7, lit(G9012_0));
    ink = INK_TITLE;
    put(7, 11, lit(G9018_0));
    put(8, 9, title);
    ink = INK_DIM;
    put(18, 12, lit(G9023_0));
    ink = INK_TEXT;
}

/* G8000 */
static void instructions(void)
{
    studio();
    put(6, 1, lit(G8000_0));
    put(7, 0, lit(G8010_0));
    put(8, 0, lit(G8020_0));
    put(9, 0, lit(G8030_0));
    put(10, 0, lit(G8040_0));
    put(11, 0, lit(G8050_0));
    put(12, 0, lit(G8060_0));
    put(13, 0, lit(G8070_0));
    press_space();
    clear(6, 13);
    put(6, 1, lit(G8080_0));
    put(7, 0, lit(G8080_1));
    put(8, 0, lit(G8090_0));
    put(9, 0, lit(G8090_1));
    put(10, 0, lit(G8100_0));
    put(11, 0, lit(G8100_1));
    press_space();
    clear(6, 13);
    put(6, 1, lit(G8110_0));
    put(7, 0, lit(G8110_1));
    put(8, 0, lit(G8120_0));
    put(9, 0, lit(G8120_1));
    put(10, 0, lit(G8130_0));
    put(11, 0, lit(G8130_1));
    put(12, 0, lit(G8140_0));
    press_space();
    clear(6, 13);
    put(6, 1, lit(G8150_0));
    put(7, 0, lit(G8150_1));
    put(8, 0, lit(G8155_0));
    put(9, 0, lit(G8160_0));
    put(10, 0, lit(G8160_1));
    put(11, 0, lit(G8170_0));
    put(12, 0, lit(G8170_1));
    put(13, 0, lit(G8180_0));
    press_space();
    clear(6, 13);
    put(6, 1, lit(G8190_0));
    put(7, 0, lit(G8190_1));
    put(8, 0, lit(G8190_2));
    press_space();
    clear(6, 13);
    put(6, 1, lit(G8200_0));
    put(7, 0, lit(G8200_1));
    put(8, 0, lit(G8210_0));
    put(9, 0, lit(G8210_1));
    put(10, 0, lit(G8220_0));
    put(11, 0, lit(G8220_1));
    put(12, 0, lit(G8220_2));
    press_space();
    clear(6, 13);
    put(6, 1, lit(G8230_0));
    put(7, 0, lit(G8230_1));
    put(8, 0, lit(G8230_2));
    put(9, 0, lit(G8240_0));
    put(10, 0, lit(G8240_1));
    put(11, 0, lit(G8240_2));
    press_space();
}

static void padded(char *to)
{
    memset(to, ' ', NAME_WIDTH);
    memcpy(to, answer, answer_len);
    to[NAME_WIDTH] = 0;
}

/* G8500 */
static void ask_name(uint8_t i)
{
    put(6, 3, lit(G8500_0));
    put(8, 3, lit(G8500_1));
    ask_row = 8;
    ask_col = 5;
    ask(K_WORD, K_ANY, 25);
    padded(names[i]);
    put(10, 3, lit(G8520_0));           /* the answer is not used */
    put(12, 3, lit(G8520_1));
    ask_row = 12;
    ask_col = 5;
    ask(K_WORD, K_ANY, 25);
}

/* G8525. The name of the quiz is the first word of the subject. */
static void ask_subject(uint8_t i, char *name)
{
    do {
        clear(6, 14);
        put(6, 3, lit(G8550_0));
        put(8, 3, lit(G8550_1));
        tapes_show(14);
        ask_row = 8;
        ask_col = 5;
        ask(K_WORD, K_ANY, 26);
        padded(subjects[i]);
        centre(11, lit(G8575_0));
        ask_row = 11;
        ask_col = 27;
        ask(K_YES_NO, 0, 2);
    } while (answer[0] == 'N');
    name_make(name, subjects[i], NAME_LEN);
}

/* G7000. Returns 0 when the quiz cannot be played. */
static uint8_t load(uint8_t i, const char *name)
{
    uint8_t found;

    view(V_STUDIO);
    ink = INK_TITLE;
    centre(1, title);
    ink = INK_BAD;
    centre(6, lit(G7015_0));
    found = quiz_load(name);
    steps_wait(50);
    studio();
    if (!found) {
        ink = INK_BAD;
        begin(name);
        join(" IS NOT ON THE TAPES");
        centre(6, text);
        press_space();
        return 0;
    }
    q_read(QUESTIONS);
    if (q_used(QUESTIONS) && memcmp(a_buf[0], "   ", 3))
        return 1;
    put(6, 1, lit(G7025_2));
    put(7, 3, lit(G7025_3));
    centre(8, subjects[i]);
    centre(9, lit(G7025_4));
    press_space();
    return 0;
}

static void stop_tape(uint16_t off, uint8_t len)
{
    studio();
    centre(9, lit(off, len));
    press_space();
}

/* G6750: one digit of the score, three rows of two characters. */
static void digit(uint8_t n, uint8_t col)
{
    uint8_t row, *d = digits[n];

    for (row = 0; row != 3; ++row) {
        put_char(17 + row, col, *d++, INK_DIGIT + row);
        put_char(17 + row, col + 1, *d++, INK_DIGIT + row);
    }
}

/* G6700 */
static void show_score(uint8_t i)
{
    uint8_t n = score[i][0];

    if (n >= 10)
        digit(n / 10, 25);
    digit(n % 10, 28);
}

/* G9900: the player with the most points, and among equals the fewest passes. */
static void leader(void)
{
    uint8_t best[PLAYERS], n = 1, z, fewer = 0, row;

    ink = INK_TEXT;
    clear(5, 19);
    best[0] = 0;
    for (z = 1; z < players; ++z) {
        winner = best[0];
        if (score[z][0] < score[winner][0])
            continue;
        if (score[z][0] == score[winner][0]) {
            fewer = 1;
            if (score[z][1] > score[winner][1])
                continue;
            if (score[z][1] == score[winner][1]) {
                best[n++] = z;
                continue;
            }
        }
        best[0] = z;
        n = 1;
        fewer = 0;
    }
    if (n == 1) {
        winner = best[0];
        if (round == 2) {
            champions[0] = '1' + winner;
            champions[1] = 0;
            centre(6, lit(G9965_0));
            centre(7, lit(G9965_1));
            tune(G9400_TUNE);
        } else {
            centre(6, lit(G9955_0));
            centre(7, lit(G9960_0));
        }
        ink = INK_TITLE;
        centre(9, names[winner]);
        ink = INK_TEXT;
        if (fewer)
            centre(11, lit(G9975_0));
        return;
    }
    if (round == 2) {
        centre(6, lit(G9987_1));
        centre(7, lit(G9987_2));
        tune(G9400_TUNE);
        centre(8, lit(G9989_0));
        centre(9, lit(G9989_1));
        row = 10;
    } else {
        centre(6, lit(G9983_0));
        centre(7, lit(G9985_0));
        row = 7;
    }
    ink = INK_TITLE;
    for (z = 0; n--; ++z) {
        winner = best[n];
        champions[z] = '1' + winner;
        centre(++row, names[winner]);
    }
    champions[z] = 0;
    ink = INK_TEXT;
}

/* G9700 */
static void scoreboard(void)
{
    uint8_t i;

    clear(6, 15);
    for (i = 0; i != players; ++i) {
        begin(names[i]);
        join(" ");
        number_add(text, score[i][0]);
        put(6 + i * 2, 1, text);
    }
}

/* G4155 to G4190. 0: wrong. 1: right. 2: the keyword is in it. */
static uint8_t judge(void)
{
    uint8_t len, key, y;

    len = trimmed(answer, answer_len);
    answer[len] = 0;
    for (y = 0; y != A_LEN - 1; ++y)
        if (a_buf[0][y] == ' ' && a_buf[0][y + 1] == ' ') {
            answer_size = y;            /* no two spaces: the last size stays */
            break;
        }
    if (len == answer_size && !memcmp(answer, a_buf[0], len))
        return 1;
    if (!memcmp(a_buf[1], lit(G4170_0), 4))
        return 0;
    key = trimmed(a_buf[1], A_LEN);
    for (y = 0; y + key <= len; ++y)
        if (!memcmp(answer + y, a_buf[1], key))
            return 2;
    return 0;
}

/* G4300 */
static void round_end(uint8_t i, uint8_t points, uint8_t passes, uint8_t *passed)
{
    uint8_t y;

    studio();
    centre(6, lit(G4300_0));
    score[i][1] += passes;
    text[0] = 0;
    count_text(points, lit(G4320_0), lit(G4320_1));
    ink = INK_TITLE;
    centre(8, text);
    ink = INK_TEXT;
    if (!passes)
        centre(10, lit(G4330_0));
    press_space();
    clear(5, 20);
    if (passes) {
        begin(lit(G4360_0));
        if (passes == 1)
            join(lit(G4360_1));
        else
            number_add(text, passes);
        put(6, 2, text);
        pause = 50;
        rest();
        if (passes > PASSES)
            passes = PASSES;
        clear(6, 7);
        for (y = 0; y != passes; ++y) {
            clear(6, 12);
            clear(18, 18);
            q_read(passed[y]);
            ink = INK_TEXT;
            wrap(q_buf, 6, 30);
            pause = 50;
            rest();
            ink = INK_GOOD;
            put(18, 1, a_buf[0]);
            pause = 100;
            rest();
        }
    }
    clear(6, 20);
    ink = INK_TITLE;
    centre(7, names[i]);
    ink = INK_TEXT;
    centre(9, lit(G4440_0));
    pause = 50;
    rest();
    clear(7, 9);
}

/* G4000: one player in the chair. */
static void chair(uint8_t i)
{
    uint8_t passed[PASSES];
    uint8_t passes = 0, points = 0, over = 0, j, n, verdict;

    clear(6, 20);
    ink = INK_TITLE;
    centre(6, names[i]);
    ink = INK_TEXT;
    centre(8, lit(G4020_0));
    ink = INK_PROMPT;
    if (round == 2)
        centre(9, lit(G4025_0));
    else
        centre(9, subjects[i]);
    ink = INK_TEXT;
    centre(11, lit(G4040_0));
    pause = 100;
    rest();
    beep(4);
    ink = INK_DIGIT;                    /* one word, four rows high */
    put(17, 7, lit(G8601_0));
    ++ink;
    put(18, 7, lit(G8610_0));
    put(19, 7, lit(G8620_0));
    ++ink;
    put(20, 7, lit(G8630_0));
    rest();

    round_start = game_clock;
    view(V_QUESTION);
    ink = INK_TITLE;
    centre(1, title);
    ink = INK_PROMPT;
    put(15, 24, lit(G6525_0));
    show_score(i);
    for (j = 0; j != share; ++j) {
        n = order[j + i * share];
        q_read(n);
        clear(12, 14);
        clear_to(15, 20, 24);
        clear(4, 9);
        ink = INK_TEXT;
        wrap(q_buf, 4, 30);
        if (game_clock - round_start > TIME) {
            over = 1;
            beep(4);
            ink = INK_BAD;
            put(10, 2, lit(G4115_0));
        }
        ink = INK_PROMPT;
        put(13, 1, lit(G4120_0));
        ask_row = 13;
        ask_col = 3;
        ask(K_WORD, K_ANY, 28);
        if (!answer_len) {
            ink = INK_BAD;
            put(13, 6, lit(G4130_0));
            pause = 50;
            rest();
            if (++passes > PASSES) {
                put(14, 3, lit(G4135_0));
                rest();
            } else {
                passed[passes - 1] = n;
            }
        } else {
            verdict = judge();
            if (verdict == 1) {
                ink = INK_GOOD;
                put(15, 6, lit(G4160_0));
            } else {
                ink = verdict ? INK_GOOD : INK_BAD;
                if (verdict)
                    put(15, 1, lit(G4190_0));
                else
                    put(15, 6, lit(G4220_0));
                ink = INK_TEXT;
                memcpy(text, a_buf[0], answer_size);
                text[answer_size] = 0;
                join(lit(G4230_0));
                wrap(text, 16, 20);
                rest();
            }
            if (verdict) {
                ++score[i][0];
                ++points;
                show_score(i);
                steps_wait(SCORE_TIME);
            }
        }
        if (over) {
            pause = 100;
            rest();
            break;
        }
        if (game_clock - round_start > TIME) {
            beep(4);
            break;
        }
    }
    if (j == share) {
        clear_to(15, 15, 24);
        ink = INK_BAD;
        put(19, 8, lit(G4295_0));
        beep(2);
        pause = 50;
        rest();
    }
    round_end(i, points, passes, passed);
}

/* --- the results on the printer: G7200 --------------------------------------*/

static void print_centre(const char *line)
{
    uint8_t len = trimmed(line, strlen(line));

    print_line((uint8_t)(31 - len) >> 1, line);
}

static void print_results(void)
{
    char *c;
    uint8_t i;

    clear(6, 18);
    centre(10, lit(G7200_0));
    centre(11, lit(G7205_0));
    press_space();
    print_open();
    print_centre(title);
    print_line(0, "");
    if (!champions[1]) {
        print_centre(lit(G7230_0));
        print_centre(lit(G7230_1));
    } else {
        print_centre(lit(G7250_0));
        print_centre(lit(G7250_1));
    }
    for (c = champions; *c; ++c)
        print_centre(names[*c - '1']);
    print_line(0, "");
    print_line(1, lit(G7300_0));
    print_line(0, "");
    for (c = champions; *c; ++c) {
        i = *c - '1';
        begin(lit(G7310_0));
        print_line(1, join(names[i]));
        begin(lit(G7320_0));
        number_add(text, score[i][0]);
        join(lit(G7320_1));
        number_add(text, score[i][1]);
        print_line(1, text);
        begin(lit(G7340_0));
        print_line(1, join(subjects[i]));
        print_line(0, "");
    }
    print_line(1, lit(G7360_0));
    print_line(0, "");
    print_close();
}

/* --- the whole contest: G1 to G400 ------------------------------------------*/

static void shuffle(void)
{
    uint8_t i, n, keep;

    for (i = 0; i != QUESTIONS; ++i)
        order[i] = i + 1;
    srand(game_clock | 1);
    for (i = 0; i != QUESTIONS; ++i) {
        n = rand() % QUESTIONS;
        keep = order[i];
        order[i] = order[n];
        order[n] = keep;
    }
}

static const struct {
    uint16_t at;
} digit_data[10] = {
    { G2100_DATA }, { G2200_DATA }, { G2210_DATA }, { G2220_DATA }, { G2230_DATA },
    { G2240_DATA }, { G2250_DATA }, { G2260_DATA }, { G2270_DATA }, { G2280_DATA }
};

/* "FIRST" to "FOURTH" */
static void add_place(uint8_t i)
{
    switch (i) {
    case 0:
        join(lit(G80_0));
        break;
    case 1:
        join(lit(G80_1));
        break;
    case 2:
        join(lit(G80_2));
        break;
    default:
        join(lit(G80_3));
    }
}

void *quiz(void)
{
    char name[NAME_LEN + 1];
    uint8_t i, row;

    strcpy(title, lit(G30_0));
    strcat(title, lit(G30_1));
    for (i = 0; i != 10; ++i)
        numbers(digit_data[i].at, digits[i], 6);
    memset(score, 0, sizeof(score));
    answer_size = 0;
    top = 4;
    name[0] = 0;
    shuffle();
    welcome();
    tune(G9400_TUNE);
    put(11, 2, lit(G100_0));
    put(12, 12, lit(G100_1));
    ask_row = 12;
    ask_col = 21;
    ask(K_YES_NO, 0, 2);
    if (answer[0] == 'Y')
        instructions();

    studio();
    put(7, 4, lit(G130_0));
    put(8, 7, lit(G130_1));
    put(10, 12, lit(G133_0));
    ask_row = 10;
    ask_col = 20;
    ask(K_TO_5, 0, 2);
    players = answer[0] - '0';
    share = QUESTIONS / players;
    clear(7, 8);
    round = 1;
    for (i = 0; i != players; ++i) {
        clear(6, 19);
        begin(lit(G160_0));
        add_place(i);
        put(6, 5, text);
        centre(7, lit(G160_1));
        pause = 100;
        rest();
        clear(6, 19);
        ask_name(i);
        do {
            ask_subject(i, name);
            /* The quiz of the player before is still in RAM. Only as many
             * characters count as the name has, as in the original. */
            if (i) {
                row = strlen(name);
                if (!memcmp(subjects[i - 1], name, row))
                    break;
            }
            clear(6, 21);
            ink = INK_TITLE;
            centre(7, lit(G165_0));
            centre(8, subjects[i]);
            centre(9, lit(G165_1));
            press_space();
            if (load(i, name)) {
                stop_tape(G175_0);
                break;
            }
        } while (1);
        chair(i);
    }

    centre(9, lit(G190_0));
    centre(10, lit(G190_1));
    pause = 150;
    rest();
    clear(9, 10);
    put(9, 4, lit(G200_0));
    put(10, 11, lit(G200_1));
    pause = 200;
    rest();
    clear(9, 10);
    scoreboard();
    press_space();
    leader();
    press_space();
    clear(6, 18);
    put(9, 2, lit(G220_0));
    put(10, 2, lit(G220_1));
    round = 2;
    pause = 300;
    rest();
    strcpy(name, lit(G230_0));
    do {
        clear(9, 10);
        ink = INK_TITLE;
        put(7, 10, lit(G240_0));
        centre(8, lit(G240_1));
        put(9, 13, lit(G240_2));
        press_space();
    } while (!load(players - 1, name));
    stop_tape(G255_0);
    clear(9, 10);
    for (i = 0; i != players; ++i) {
        begin(lit(G260_0));
        add_place(i);
        centre(6, text);
        centre(7, lit(G265_0));
        centre(8, lit(G270_0));
        ink = INK_TITLE;
        centre(10, names[i]);
        ink = INK_TEXT;
        begin(lit(G280_0));
        count_text(score[i][0], lit(G270_1), lit(G270_2));
        centre(11, text);
        begin(lit(G290_0));
        centre(12, join(subjects[i]));
        press_space();
        chair(i);
    }

    studio();
    put(9, 4, lit(G310_0));
    put(10, 8, lit(G310_1));
    pause = 150;
    rest();
    clear(9, 10);
    put(9, 4, lit(G320_0));
    put(10, 11, lit(G320_1));
    pause = 300;
    rest();
    scoreboard();
    press_space();
    leader();
    rest();
    clear(5, 15);
    centre(9, lit(G330_0));
    text[0] = 0;
    count_text(score[winner][0], lit(G340_0), lit(G340_1));
    ink = INK_TITLE;
    centre(10, text);
    begin(lit(G350_0));
    count_text(score[winner][1], lit(G350_1), lit(G350_2));
    centre(11, text);
    ink = INK_TEXT;
    rest();
    put(17, 6, lit(G370_0));
    put(18, 11, lit(G370_1));
    ask_row = 18;
    ask_col = 20;
    ask(K_YES_NO, 0, 2);
    if (answer[0] == 'Y')
        print_results();
    clear(17, 18);
    pause = 50;
    rest();
    clear(8, 15);
    centre(6, lit(G378_0));
    ink = INK_TITLE;
    for (i = 0; i != players; ++i)
        centre(8 + i, names[i]);
    ink = INK_TEXT;
    centre(9 + players, lit(G390_0));
    pause = 300;
    rest();
    return 0;
}
