/* The files on the card: the originals' texts and data tapes, the pictures at
 * the end of the NEX, the player's own quizzes and the printer. */
#include <errno.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>

#include "mem/mem.h"
#include "file/file.h"
#include "spooge.h"
#include "mm.h"

#define BUF ((char *)SP_PTR(FILE_BUF))

/* --- the pictures ----------------------------------------------------------*/

static const uint8_t view_pages[VIEWS] = { 18, 48, 58, 68, 78 };

static void page_put(uint8_t page, uint16_t offset, uint16_t n)
{
    uint8_t old = sp_mmu_slot_get(7);

    sp_mmu_slot_map(7, page);
    memcpy(SP_PTR(0xE000) + offset, BUF, n);
    sp_mmu_slot_map(7, old);
}

/* They are before SPO/OGE's own data in the NEX, so they end where it starts. */
void views_load(uint8_t first, uint8_t n)
{
    uint8_t page, i;

    sp_nex_data_seek((first - (int8_t)VIEWS) * (int32_t)VIEW_SIZE);
    while (n--) {
        page = view_pages[first++];
        for (i = 0; i != 20; ++i) {
            sp_nex_data_read(BUF, FILE_BUF_SIZE);
            page_put(page + (i >> 1), (i & 1) ? 0x1000 : 0, FILE_BUF_SIZE);
        }
    }
}

/* --- the data tapes ---------------------------------------------------------
 *
 * In both files the quizzes have the same places: the header of the questions,
 * the questions, the answers. */
static const uint16_t tape_places[2][3] = {
    { 45 + 2, 75, 16113 }, { 22119 + 2, 22149, 38187 }
};
#define FILE_SIDE_A   1         /* its number in orig_files. Side B is the next */

static orig_read_t request;
static char name_buf[NAME_LEN + 3];
static uint8_t last_side;       /* the tape in the recorder: 0 is A, 1 is B */

char tapes[TAPES_MAX][NAME_LEN + 1];

static uint8_t orig_get(uint8_t file, uint16_t pos, uint16_t len, uint8_t page)
{
    request.file = file;
    request.pos = pos;
    request.len = len;
    request.page = page;
    request.off = 0;
    return (uint8_t)(uint16_t)sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK) == SPO_OK;
}

/* The name of quiz n of a side, without its Q, to name_buf. */
static void tape_name(uint8_t side, uint8_t n)
{
    uint8_t old, i;

    orig_get(FILE_SIDE_A + side, tape_places[n][0], 10, SPO_PAGE_STAGING);
    old = sp_mmu_slot_get(7);
    sp_mmu_slot_map(7, SPO_PAGE_STAGING);
    memcpy(name_buf, SP_PTR(0xE000), 10);
    sp_mmu_slot_map(7, old);
    for (i = 10; i > 1 && name_buf[i - 1] == ' '; --i)
        ;
    name_buf[i - 1] = 0;
}

/* --- the player's quizzes: NAME.TAP ----------------------------------------*/

#define TAP_BYTES     22062UL   /* its size */
#define Q_HEAD        5         /* the array's own header in a tape block */
#define A_HEAD        7

static char path[NAME_LEN + 5];
static uint8_t file;
static uint8_t check;
static uint8_t failed;

static const uint8_t q_head[Q_HEAD] = { 2, QUESTIONS, 0, Q_LEN, 0 };
static const uint8_t a_head[A_HEAD] = { 3, QUESTIONS, 0, 2, 0, A_LEN, 0 };

/* Any character that is no letter or digit becomes a _, because many of them
 * cannot be in a file name. */
static void path_make(const char *name)
{
    char *p = path;
    char c;

    while ((c = *name++) != 0) {
        if (c < '0' || c > 'Z' || (c > '9' && c < 'A'))
            c = '_';
        *p++ = c;
    }
    strcpy(p, ".TAP");
}

static void put(uint16_t n)
{
    uint16_t i;

    for (i = 0; i != n; ++i)
        check ^= BUF[i];
    if (!failed && (esx_f_write(file, BUF, n) != n || errno))
        failed = 1;
}

static void put_word(char *p, uint16_t n)
{
    p[0] = (char)n;
    p[1] = (char)(n >> 8);
}

/* One tape file: its header block, then its data block. */
static void array_put(const char *name, char letter, const uint8_t *head, uint8_t head_len,
                      uint8_t page, uint16_t size)
{
    uint16_t n;
    uint8_t old, half, len = strlen(name);

    errno = 0;
    put_word(BUF, 19);
    put(2);
    check = 0;
    memset(BUF, ' ', 19);
    BUF[0] = 0;
    BUF[1] = 2;                         /* an array of characters */
    memcpy(BUF + 2, name, len);
    BUF[2 + len] = letter;
    put_word(BUF + 12, head_len + size);
    BUF[14] = 0;
    BUF[15] = (char)(letter + 0x80);    /* the array's name in the original */
    BUF[16] = 0;
    BUF[17] = letter;
    put(18);
    BUF[0] = check;
    put(1);

    put_word(BUF, head_len + size + 2);
    put(2);
    check = 0;
    BUF[0] = (char)0xFF;
    memcpy(BUF + 1, head, head_len);
    put(1 + head_len);
    for (half = 0; size; ++half) {
        n = size > FILE_BUF_SIZE ? FILE_BUF_SIZE : size;
        old = sp_mmu_slot_get(7);
        sp_mmu_slot_map(7, page + (half >> 1));
        memcpy(BUF, SP_PTR(0xE000) + ((half & 1) ? 0x1000 : 0), n);
        sp_mmu_slot_map(7, old);
        put(n);
        size -= n;
    }
    BUF[0] = check;
    put(1);
}

uint8_t quiz_save(const char *name)
{
    path_make(name);
    errno = 0;
    file = esx_f_open(path, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
    if (errno)
        return 0;
    failed = 0;
    array_put(name, 'Q', q_head, Q_HEAD, PAGE_Q, Q_SIZE);
    array_put(name, 'A', a_head, A_HEAD, PAGE_A, A_SIZE);
    errno = 0;
    esx_f_close(file);
    if (failed || errno) {
        esx_f_unlink(path);
        return 0;
    }
    return 1;
}

static void get(uint16_t n)
{
    if (!failed && esx_f_read(file, BUF, n) != n)
        failed = 1;
}

static void array_get(uint8_t head_len, uint8_t page, uint16_t size)
{
    uint16_t n;
    uint8_t half = 0;

    get(21 + 3);
    if (BUF[0] != 19 || BUF[3] != 2)
        failed = 1;
    get(head_len);
    while (size && !failed) {
        n = size > FILE_BUF_SIZE ? FILE_BUF_SIZE : size;
        get(n);
        page_put(page + (half >> 1), (half & 1) ? 0x1000 : 0, n);
        ++half;
        size -= n;
    }
    get(1);
}

static uint8_t card_load(const char *name)
{
    path_make(name);
    errno = 0;
    file = esx_f_open(path, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (errno)
        return 0;
    failed = 0;
    array_get(Q_HEAD, PAGE_Q, Q_SIZE);
    array_get(A_HEAD, PAGE_A, A_SIZE);
    esx_f_close(file);
    errno = 0;
    return !failed;
}

uint8_t quiz_load(const char *name)
{
    uint8_t i, side, n;

    if (!name[0])
        return 0;
    if (card_load(name))
        return 1;
    /* The tape in the recorder first: each side has a GENERAL of its own. */
    for (i = 0; i != 2; ++i) {
        side = last_side ^ i;
        for (n = 0; n != 2; ++n) {
            tape_name(side, n);
            if (!strcmp(name, name_buf)) {
                last_side = side;
                return orig_get(FILE_SIDE_A + side, tape_places[n][1], Q_SIZE, PAGE_Q) &&
                       orig_get(FILE_SIDE_A + side, tape_places[n][2], A_SIZE, PAGE_A);
            }
        }
    }
    return 0;
}

static uint8_t tape_count;

static void tape_add(const char *name)
{
    uint8_t i;

    for (i = 0; i != tape_count; ++i)
        if (!strcmp(tapes[i], name))
            return;
    if (tape_count != TAPES_MAX)
        strcpy(tapes[tape_count++], name);
}

uint8_t tapes_find(void)
{
    struct esx_dirent_slice *slice;
    uint8_t side, n, dir;
    char *entry = BUF;
    char *dot;

    tape_count = 0;
    for (side = 0; side != 2; ++side)
        for (n = 0; n != 2; ++n) {
            tape_name(side, n);
            tape_add(name_buf);
        }
    errno = 0;
    strcpy(path, ".");
    dir = esx_f_opendir(path);
    if (errno)
        return tape_count;
    while (esx_f_readdir(dir, entry) == 1 && !errno) {
        dot = strchr(entry + 1, '.');
        slice = esx_slice_dirent(entry);
        if (!dot || strcmp(dot, ".TAP") || dot - entry > NAME_LEN + 1 || slice->size != TAP_BYTES)
            continue;
        *dot = 0;
        tape_add(entry + 1);
    }
    esx_f_closedir(dir);
    errno = 0;
    return tape_count;
}

/* --- the printer -----------------------------------------------------------*/

static char printer[] = "PRINTER.TXT";
static struct esx_stat info;

void print_open(void)
{
    errno = 0;
    failed = 0;
    file = esx_f_open(printer, ESX_MODE_W | ESX_MODE_OPEN_CREAT);
    if (errno) {
        failed = 1;
        return;
    }
    if (!esx_f_fstat(file, &info))
        esx_f_seek(file, info.size, ESX_SEEK_SET);
    errno = 0;
}

void print_line(uint8_t column, const char *text)
{
    uint8_t len = strlen(text);

    memset(BUF, ' ', column);
    memcpy(BUF + column, text, len);
    len += column;
    while (len && BUF[len - 1] == ' ')
        --len;
    BUF[len] = '\r';
    BUF[len + 1] = '\n';
    put(len + 2);
}

void print_close(void)
{
    if (!failed)
        esx_f_close(file);
    errno = 0;
}
