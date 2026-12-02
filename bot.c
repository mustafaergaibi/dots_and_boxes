/* STUB bot, only for testing the menu and game loop.
 * Mustafa's real bot.c replaces this file. */
#include "bot.h"

void bot_init(unsigned int seed) {
    (void)seed;
}

/* Plays the first valid line it finds. */
void bot_choose_move(const Board *b, char me, int *r1, int *c1, int *r2, int *c2) {
    (void)me;
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++)
            if (board_is_valid_move(b, r, c, r, c + 1)) {
                *r1 = r; *c1 = c; *r2 = r; *c2 = c + 1;
                return;
            }
    for (int r = 0; r < DOT_ROWS - 1; r++)
        for (int c = 0; c < DOT_COLS; c++)
            if (board_is_valid_move(b, r, c, r + 1, c)) {
                *r1 = r; *c1 = c; *r2 = r + 1; *c2 = c;
                return;
            }
}
