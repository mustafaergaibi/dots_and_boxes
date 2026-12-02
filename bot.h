#ifndef BOT_H
#define BOT_H

#include "board.h"

/* ---- Implemented by Mustafa in bot.c ---- */

/* Call once at program start, e.g. bot_init((unsigned) time(NULL)).
 * Seeds the random choice between equally good moves. */
void bot_init(unsigned int seed);

/* Chooses one line for player `me` ('A' or 'B') and writes it to r1 c1 r2 c2.
 * Never changes *b. Only called when the game is not over.
 * The move it returns must always pass board_is_valid_move. */
void bot_choose_move(const Board *b, char me, int *r1, int *c1, int *r2, int *c2);

#endif
