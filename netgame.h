#ifndef NETGAME_H
#define NETGAME_H

/* ---- Implemented by Mustafa in netgame.c (Sprint 3) ---- */

/* Plays one game over socket fd. me = 'A' on the host, 'B' on the machine that joins.
 * My turn: read from keyboard, validate, apply, send.
 * Their turn: take the move from the mailbox (mailbox.h, written by Ramez), validate, apply. */
void game_run_network(int fd, char me);

#endif
