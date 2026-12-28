/* Quizmaster: the quiz editor. A comment such as E2500 is the line of the
 * original's BASIC program that the code is from. */
#include <stdlib.h>
#include <string.h>

#include "game/ui.h"

static uint8_t marked[QUESTIONS + 1];   /* D: the questions to delete */
static uint8_t marks;                   /* DC */
static char text[64];

/* E8400 */
static void desk(void)
{
    view(V_DESK);
    ink = INK_TITLE;
    centre(1, title);
    ink = INK_TEXT;
}

/* E8000 */
static void card(void)
{
    view(V_CARD);
    ink = INK_CARD_HEAD;
    centre(1, title);
    ink = INK_CARD;
}

/* E8100 */
static void welcome(void)
{
    char *p;

    view(V_STUDIO);
    ink = INK_PROMPT;
    put(ROW_BOARD, 7, lit(E8120_0));
    ink = INK_TITLE;
    centre(8, lit(E8130_0));
    centre(9, title);
    ink = INK_DIM;
    p = lit(E8135_0);
    p[2] = (char)T_SIGN;
    centre(18, p);
    ink = INK_TEXT;
}

static void question_text(uint16_t n)
{
    strcpy(text, lit(E9000_0));
    number_add(text, n);
}

/* E8900 */
static void no_room(void)
{
    beep(2);
    clear(18, 21);
    ink = INK_CARD_HEAD;
    centre(19, lit(E8910_0));
    centre(20, lit(E8920_0));
    centre(21, lit(E8930_0));
    ink = INK_CARD;
    steps_wait(250);
}

/* E9000 */
static void no_question(uint16_t n)
{
    clear(19, 21);
    beep(2);
    question_text(n);
    ink = INK_CARD_HEAD;
    centre(19, text);
    centre(20, lit(E9005_0));
    ink = INK_CARD;
    steps_wait(250);
}

/* E9100 */
static void out_of_range(uint16_t n)
{
    beep(2);
    clear(19, 21);
    beep(2);
    strcpy(text, lit(E9101_0));
    number_add(text, n);
    ink = INK_CARD_HEAD;
    centre(19, text);
    centre(20, lit(E9105_0));
    ink = INK_CARD;
    steps_wait(250);
}

/* E9200 */
static void last_question(uint16_t n)
{
    strcpy(text, lit(E9200_0));
    number_add(text, n - 1);
    ink = INK_CARD_HEAD;
    centre(19, text);
    centre(20, lit(E9205_0));
    ink = INK_CARD;
    steps_wait(250);
}

/* E8200 */
static void show_question(uint8_t n)
{
    strcpy(text, lit(E8200_0));
    number_add(text, n);
    ink = INK_CARD_HEAD;
    put(3, 0, text);
    put(13, 0, lit(E8250_0));
    put(15, 0, lit(E8250_1));
    ink = INK_CARD_TYPE;
    q_read(n);
    wrap(q_buf, 5, 30);
    put(14, 1, a_buf[0]);
    put(16, 1, a_buf[1]);
    ink = INK_CARD;
}

static void fill(char *to, uint8_t size)
{
    memset(to, ' ', size);
    memcpy(to, answer, answer_len < size ? answer_len : size);
    to[size] = 0;
}

/* E6000: a question, its answer and its keyword. Returns 0 when the player
 * gives no question. */
static uint8_t question_get(uint8_t n)
{
    ink = INK_CARD_HEAD;
    put(5, 0, lit(E6000_3));
    ink = INK_CARD;
    centre(20, lit(E6005_0));
    clear_hint = 1;
    ask_row = 5;
    ask_col = 2;
    ask_question();
    clear_hint = 0;
    if (!answer_len) {
        steps_wait(50);
        return 0;
    }
    q_read(n);
    fill(q_buf, Q_LEN);
    ink = INK_CARD_HEAD;
    put(13, 0, lit(E6070_0));
    put(14, 0, lit(E6070_1));
    ask_row = 14;
    ask_col = 2;
    ask(K_ANY, K_ANY, 28);
    fill(a_buf[0], A_LEN);
    put(15, 0, lit(E6100_0));
    put(16, 0, lit(E6100_1));
    ask_row = 16;
    ask_col = 2;
    ask(K_WORD, K_ANY, 27);
    if (!answer_len) {
        strcpy(answer, lit(E6120_1));
        answer_len = 4;
        ink = INK_CARD_TYPE;
        put(16, 2, answer);
    }
    fill(a_buf[1], A_LEN);
    q_write(n);
    ink = INK_CARD;
    steps_wait(50);
    return 1;
}

/* E2500 */
static void add(void)
{
    uint8_t n;

    card();
    do {
        if (q_used(QUESTIONS)) {
            no_room();
            return;
        }
        for (n = 1; q_used(n); ++n)
            ;
        clear(3, 21);
        strcpy(text, lit(E2510_0));
        number_add(text, n);
        ink = INK_CARD_HEAD;
        put(3, 0, text);
        ink = INK_CARD;
    } while (question_get(n));
}

/* The two lines that ask for a question, and its number. */
static uint16_t number_ask(uint16_t off, uint8_t len)
{
    clear(5, 21);
    centre(6, lit(E2610_0));
    centre(7, lit(off, len));
    put(8, 14, lit(E2630_0));
    ask_row = 8;
    ask_col = 16;
    ask(K_DIGIT, K_DIGIT, 4);
    return atoi(answer);
}

/* E5000: the marked questions go, and the ones behind them move up. */
static void compact(uint8_t from)
{
    uint8_t last, n, y, gaps;

    for (last = QUESTIONS; last && !q_used(last); --last)
        ;
    for (n = from; n <= last; ++n)
        if (marked[n])
            q_clear(n);
    for (n = from; n < last; ++n)
        for (gaps = 0; !q_used(n) && gaps <= marks; ++gaps) {
            for (y = n; y < last; ++y) {
                q_read(y + 1);
                q_write(y);
            }
            if (q_used(n))
                break;
        }
    for (n = last - marks + 1; marks && n <= last; ++n)
        q_clear(n);
}

/* E2600 */
static void delete(void)
{
    uint16_t n;
    uint8_t from;

    marks = 0;
    memset(marked, 0, sizeof(marked));
    card();
    n = number_ask(E2620_0);
    from = n;
    for (;; ++n) {
        if (n > QUESTIONS && marks) {
            last_question(n);
            break;
        }
        if (n > QUESTIONS || !n) {
            out_of_range(n);
            return;
        }
        if (!q_used(n)) {
            no_question(n);
            break;
        }
        clear(3, 21);
        show_question(n);
        put(20, 5, lit(E2650_0));
        ask_row = 20;
        ask_col = 25;
        ask(K_YES_NO_QUIT, 0, 2);
        if (answer[0] == 'Q')
            break;
        if (answer[0] == 'Y') {
            ++marks;
            marked[n] = 1;
        }
    }
    compact(from);
}

/* E2700 */
static void replace(void)
{
    uint16_t n;
    uint8_t done = 0;

    card();
    for (n = number_ask(E2720_0);; ++n) {
        if (n > QUESTIONS && done) {
            last_question(n);
            return;
        }
        if (n > QUESTIONS || !n) {
            out_of_range(n);
            return;
        }
        if (!q_used(n)) {
            no_question(n);
            return;
        }
        clear(3, 21);
        show_question(n);
        put(20, 5, lit(E2750_0));
        ask_row = 20;
        ask_col = 25;
        ask(K_YES_NO_QUIT, 0, 2);
        if (answer[0] == 'Q')
            return;
        if (answer[0] == 'Y') {
            done = 1;
            clear(4, 21);
            question_get(n);
        }
    }
}

/* E2800 */
static void review(void)
{
    uint16_t n;

    card();
    for (n = number_ask(E2820_0);; ++n) {
        if (n > QUESTIONS || !n) {
            out_of_range(n);
            return;
        }
        if (!q_used(n)) {
            no_question(n);
            return;
        }
        clear(3, 21);
        show_question(n);
        put(20, 2, lit(E2850_0));
        ask_row = 20;
        ask_col = 28;
        ask(K_YES_NO, 0, 2);
        if (answer[0] == 'N')
            return;
    }
}

/* E9300 */
static void print_question(uint8_t n)
{
    char *p = q_buf;
    uint8_t left, z, take;

    q_read(n);
    print_line(0, "");
    strcpy(text, lit(E9300_0));
    number_add(text, n);
    print_line(0, text);
    left = trimmed(q_buf, Q_LEN);
    p[left] = 0;
    while (left > 30) {
        take = 31;
        for (z = 31; z; --z)
            if (p[z - 1] == ' ') {
                take = z;
                break;
            }
        memcpy(text, p, take);
        text[take] = 0;
        print_line(0, text);
        p += take;
        left -= take;
    }
    print_line(0, p);
    print_line(0, "");
    print_line(0, lit(E9350_0));
    print_line(0, a_buf[0]);
    print_line(0, lit(E9350_1));
    print_line(0, a_buf[1]);
    print_line(0, "");
    print_line(0, "");
}

/* E2900 */
static void print(void)
{
    uint16_t n;

    card();
    centre(6, lit(E2900_0));
    centre(7, lit(E2901_0));
    ask_row = 7;
    ask_col = 24;
    ask(K_DIGIT, K_DIGIT, 4);
    n = atoi(answer);
    if (n > QUESTIONS || !n) {
        out_of_range(n);
        return;
    }
    if (!q_used(n)) {
        no_question(n);
        return;
    }
    clear(5, 21);
    centre(6, lit(E2908_0));
    centre(7, lit(E2910_0));
    press_space();
    clear(6, 21);
    centre(7, lit(E2920_0));
    print_open();
    print_line(7, title);
    print_line(0, "");
    do {
        print_question(n++);
    } while (n <= QUESTIONS && q_used(n));
    print_close();
}

/* E2000. `choice` is a key that the menu takes at once, or 0. */
static void edit(char choice)
{
    for (;;) {
        if (!choice) {
            desk();
            put(7, 10, lit(E9510_0));
            put(8, 10, lit(E9510_1));
            put(9, 10, lit(E9510_2));
            put(10, 10, lit(E9510_3));
            put(11, 10, lit(E9510_4));
            put(12, 10, lit(E9510_5));
            ink = INK_INPUT;
            for (choice = 0; choice != 6; ++choice) {
                text[0] = '1' + choice;
                text[1] = '.';
                text[2] = 0;
                put(7 + choice, 7, text);
            }
            ink = INK_PROMPT;
            put(19, 2, lit(E2030_0));
            ink = INK_TEXT;
            top = 6;
            ask_row = 19;
            ask_col = 29;
            ask(K_TO_5, 0, 2);
            choice = answer[0];
        }
        switch (choice) {
        case '1':
            add();
            break;
        case '2':
            delete();
            break;
        case '3':
            replace();
            break;
        case '4':
            review();
            break;
        case '5':
            print();
            break;
        default:
            return;
        }
        choice = 0;
    }
}

/* E1000 */
static void create(void)
{
    uint8_t n;

    if (q_used(1)) {
        clear(4, 21);
        centre(6, lit(E1010_0));
        centre(7, lit(E1020_0));
        ask_row = 7;
        ask_col = 28;
        ask(K_YES_NO, 0, 2);
        if (answer[0] == 'N') {
            centre(10, lit(E1040_1));
            centre(11, lit(E1040_2));
            steps_wait(250);
            return;
        }
        for (n = 1; n <= QUESTIONS; ++n)
            q_clear(n);
    }
    edit('1');
}

/* E3000 */
static void save(void)
{
    char name[NAME_LEN + 1];

    do {
        desk();
        centre(7, lit(E3005_0));
        centre(8, lit(E3010_0));
        put(10, 2, lit(E3020_0));
        ask_row = 10;
        ask_col = 4;
        ask(K_WORD, K_ANY, 26);
        if (!answer_len)
            return;                     /* the card has no file with no name */
        name_make(name, answer, answer_len);
        centre(13, lit(E3023_0));
        ask_row = 13;
        ask_col = 26;
        ask(K_WORD, K_ANY, 6);
    } while (!strcmp(answer, lit(E3024_0)));
    clear(7, 16);
    centre(7, lit(E3045_0));
    if (!quiz_save(name)) {
        clear(7, 8);
        ink = INK_BAD;
        centre(7, "THE CARD DID NOT TAKE THE QUIZ");
        ink = INK_TEXT;
        beep(2);
        steps_wait(250);
        return;
    }
    steps_wait(50);
    clear(7, 8);
    centre(7, lit(E3055_0));
    centre(9, lit(E3055_1));
    steps_wait(100);
    clear(7, 9);
    centre(7, lit(E3065_0));
    steps_wait(200);
}

/* E4000 */
static void load(void)
{
    char name[NAME_LEN + 1];

    clear(8, 19);
    if (q_used(1)) {
        clear(7, 7);
        centre(7, lit(E4003_0));
        ask_row = 7;
        ask_col = 29;
        ask(K_YES_NO, 0, 2);
        if (answer[0] == 'N')
            return;
    }
    for (;;) {
        clear(7, 19);
        centre(7, lit(E4009_0));
        centre(8, lit(E4010_0));
        put(10, 2, lit(E4020_0));
        tapes_show(13);
        ask_row = 10;
        ask_col = 4;
        ask(K_WORD, K_ANY, 26);
        if (!answer_len)
            return;
        name_make(name, answer, answer_len);
        clear(7, 21);
        ink = INK_TITLE;
        centre(7, lit(E4025_0));
        centre(8, answer);
        centre(9, lit(E4025_1));
        press_space();
        clear(7, 21);
        ink = INK_PROMPT;
        centre(6, lit(E4057_0));
        centre(7, lit(E4057_1));
        ink = INK_TEXT;
        if (quiz_load(name))
            break;
        clear(6, 20);
        ink = INK_BAD;
        strcpy(text, name);
        strcat(text, " IS NOT ON THE TAPES");
        centre(7, text);
        ink = INK_TEXT;
        beep(2);
        steps_wait(150);
    }
    steps_wait(50);
    clear(6, 20);
    centre(8, lit(E4080_0));
    centre(10, lit(E4080_1));
    steps_wait(100);
}

/* E500 */
void *editor(void)
{
    uint8_t n;

    strcpy(title, lit(E40_0));
    welcome();
    tune(E8140_TUNE);
    steps_wait(150);
    for (n = 1; n <= QUESTIONS; ++n)
        q_clear(n);
    for (;;) {
        desk();
        put(8, 10, lit(E9500_0));
        put(9, 10, lit(E9500_1));
        put(10, 10, lit(E9500_2));
        put(11, 10, lit(E9500_3));
        put(12, 10, lit(E9500_4));
        ink = INK_INPUT;
        for (n = 0; n != 5; ++n) {
            text[0] = '1' + n;
            text[1] = '.';
            text[2] = 0;
            put(8 + n, 7, text);
        }
        ink = INK_PROMPT;
        put(19, 2, lit(E520_0));
        ink = INK_TEXT;
        top = 5;
        ask_row = 19;
        ask_col = 29;
        ask(K_TO_5, 0, 2);
        switch (answer[0]) {
        case '1':
            create();
            break;
        case '2':
            edit(0);
            break;
        case '3':
            save();
            break;
        case '4':
            load();
            break;
        default:
            return 0;
        }
    }
}
