/* PLACEHOLDER implementation of netgame.h so the menu and mailbox can be tested.
 * Mustafa's real netgame.c replaces this file. */
#include <pthread.h>
#include "netgame.h"
#include "board.h"
#include "display.h"
#include "input.h"
#include "mailbox.h"
#include "net.h"

static char other_player(char p) {
    return p == 'A' ? 'B' : 'A';
}

void game_run_network(int fd, char me) {
    Board b;
    Mailbox mb;
    pthread_t tid;
    char player = 'A';                        /* the host (A) moves first */
    int r1, c1, r2, c2;
    int finished = 0;

    if (mailbox_start(&mb, fd, &tid) != 0) {
        net_close(fd);
        return;
    }

    board_init(&b);
    display_board(&b);

    while (!board_game_over(&b)) {
        if (player == me) {
            display_prompt(player);
            int status = read_move(&r1, &c1, &r2, &c2);
            if (status == INPUT_EOF)
                break;                        /* keyboard closed: quit */
            if (status == INPUT_BAD || !board_is_valid_move(&b, r1, c1, r2, c2)) {
                display_invalid_move();
                continue;
            }
            if (net_send_move(fd, r1, c1, r2, c2) != 0) {
                display_disconnected();
                break;
            }
        } else {
            if (mailbox_take(&mb, &r1, &c1, &r2, &c2) != 0 ||
                !board_is_valid_move(&b, r1, c1, r2, c2)) {
                display_disconnected();
                break;
            }
        }

        int gained = board_apply_move(&b, r1, c1, r2, c2, player);
        display_scores(&b);
        display_board(&b);

        if (gained == 0)                      /* completing a box = extra turn */
            player = other_player(player);
    }

    if (board_game_over(&b)) {
        display_winner(&b, board_winner(&b));
        finished = 1;
    }
    (void)finished;

    mailbox_stop(&mb, tid);
    net_close(fd);
}
