#include <time.h>
#include "bot.h"
#include "display.h"
#include "game.h"
#include "input.h"
#include "net.h"
#include "netgame.h"

#define IP_MAX_LEN 64

/* Menu option 3: 1) Host (plays A) or 2) Join (plays B). */
static void run_network_game(void) {
    int choice = 0;
    int fd;
    char me;

    for (;;) {
        display_network_menu();
        int status = read_mode(&choice);
        if (status == INPUT_EOF)
            return;
        if (status == INPUT_OK && (choice == 1 || choice == 2))
            break;
    }

    if (choice == 1) {                    /* host: waits, then plays A */
        display_waiting();
        fd = net_host(NET_PORT);
        me = 'A';
    } else {                              /* join: asks for the IP, plays B */
        char ip[IP_MAX_LEN];
        display_ask_ip();
        if (read_line(ip, sizeof ip) == INPUT_EOF)
            return;
        fd = net_join(ip, NET_PORT);
        me = 'B';
    }

    if (fd < 0) {
        display_network_error();
        return;
    }
    game_run_network(fd, me);
}

int main(void) {
    int mode = 0;

    bot_init((unsigned int) time(NULL));

    /* ask until the answer is 1, 2 or 3 */
    for (;;) {
        display_menu();
        int status = read_mode(&mode);
        if (status == INPUT_EOF)
            return 0;                     /* input closed: exit */
        if (status == INPUT_OK && (mode == MODE_TWO_PLAYERS || mode == MODE_VS_BOT
                                   || mode == MODE_NETWORK))
            break;
        /* bad input or a number other than 1, 2 or 3: show the menu again */
    }

    if (mode == MODE_NETWORK)
        run_network_game();
    else
        game_run(mode);
    return 0;
}
