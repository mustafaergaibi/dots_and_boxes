#ifndef GAME_H
#define GAME_H

/* ---- Changed by Ramez in game.c ---- */

#define MODE_TWO_PLAYERS 1
#define MODE_VS_BOT      2

/* Plays one full game. MODE_VS_BOT: the human is A and moves first, the bot is B. */
void game_run(int mode);

#endif
