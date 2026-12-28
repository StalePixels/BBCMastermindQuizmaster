/* What z88dk has and your computer does not. */
#include <stdlib.h>
char *utoa(unsigned int n, char *s, int base);

/* The text rows are compared with the original's. */
#ifndef ROW_BOARD
#define ROW_BOARD 3
#endif
