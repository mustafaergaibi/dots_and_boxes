#include <time.h>
#include "bot.h"
#include "display.h"
#include "game.h"
#include "input.h"

int main(void) {
    int mode = 0;

    bot_init((unsigned int) time(NULL));

    /* ask until the answer is 1 or 2 */
    for (;;) {
        display_menu();
        int status = read_mode(&mode);
        if (status == INPUT_EOF)
            return 0;                     /* input closed: exit */
        if (status == INPUT_OK && (mode == MODE_TWO_PLAYERS || mode == MODE_VS_BOT))
            break;
        /* bad input or a number other than 1 or 2: show the menu again */
    }

    game_run(mode);
    return 0;
}
