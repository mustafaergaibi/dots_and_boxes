/* Tests for bot.c — build and run with:  make test_bot && ./test_bot
 *   1. 1000 games of the bot against a random player: every bot move must pass
 *      board_is_valid_move and every game must end with all 20 boxes claimed.
 *      Prints the bot's win rate (for the report).
 *   2. Fixed positions: the bot takes a box with 3 sides, and never draws a
 *      box's 3rd side while a safe line exists.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "bot.h"

#define GAMES 1000

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

/* A random player: picks any undrawn line. */
static void random_move(const Board *b, int *r1, int *c1, int *r2, int *c2) {
    int moves[64][4], n = 0;
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++)
            if (board_is_valid_move(b, r, c, r, c + 1)) {
                moves[n][0] = r; moves[n][1] = c; moves[n][2] = r; moves[n][3] = c + 1; n++;
            }
    for (int r = 0; r < DOT_ROWS - 1; r++)
        for (int c = 0; c < DOT_COLS; c++)
            if (board_is_valid_move(b, r, c, r + 1, c)) {
                moves[n][0] = r; moves[n][1] = c; moves[n][2] = r + 1; moves[n][3] = c; n++;
            }
    int k = rand() % n;
    *r1 = moves[k][0]; *c1 = moves[k][1]; *r2 = moves[k][2]; *c2 = moves[k][3];
}

/* Plays one game: bot is `bot_player`, the random player is the other one.
 * A always moves first. Returns the winner ('A', 'B' or 'T'). */
static char play_game(char bot_player) {
    Board b;
    char player = 'A';
    int r1, c1, r2, c2, moves = 0;

    board_init(&b);
    while (!board_game_over(&b)) {
        if (player == bot_player) {
            Board before = b;
            bot_choose_move(&b, player, &r1, &c1, &r2, &c2);
            CHECK(memcmp(&before, &b, sizeof b) == 0);   /* bot never changes *b */
            if (!board_is_valid_move(&b, r1, c1, r2, c2)) {
                printf("FAIL: bot chose invalid move %d %d %d %d\n", r1, c1, r2, c2);
                failures++;
                return '?';
            }
        } else {
            random_move(&b, &r1, &c1, &r2, &c2);
        }
        if (board_apply_move(&b, r1, c1, r2, c2, player) == 0)
            player = player == 'A' ? 'B' : 'A';
        if (++moves > 49) {                  /* a game has exactly 49 lines */
            printf("FAIL: game did not end after 49 moves\n");
            failures++;
            return '?';
        }
    }
    CHECK(board_score(&b, 'A') + board_score(&b, 'B') == TOTAL_BOXES);
    CHECK(moves == 49);
    return board_winner(&b);
}

static void test_many_games(void) {
    int wins = 0, ties = 0;
    for (int g = 0; g < GAMES; g++) {
        char bot = (g % 2 == 0) ? 'B' : 'A';  /* bot moves second half the time */
        char w = play_game(bot);
        if (w == bot) wins++;
        else if (w == 'T') ties++;
    }
    printf("Bot vs random player: %d games, %d wins, %d ties, %d losses (win rate %.1f%%)\n",
           GAMES, wins, ties, GAMES - wins - ties, 100.0 * wins / GAMES);
}

/* The bot must take a box that already has 3 sides. */
static void test_takes_box(void) {
    Board b; board_init(&b);
    board_apply_move(&b, 0, 0, 0, 1, 'A');   /* top of box (0,0) */
    board_apply_move(&b, 1, 0, 1, 1, 'A');   /* bottom */
    board_apply_move(&b, 0, 0, 1, 0, 'A');   /* left: right side is missing */
    int r1, c1, r2, c2;
    bot_choose_move(&b, 'B', &r1, &c1, &r2, &c2);
    CHECK(board_apply_move(&b, r1, c1, r2, c2, 'B') == 1);
    CHECK(b.box[0][0] == 'B');
}

/* While a safe line exists, the bot never gives a box its 3rd side. */
static void test_no_third_side(void) {
    for (int trial = 0; trial < 200; trial++) {
        Board b; board_init(&b);
        /* box (1,1) and box (2,3) get 2 sides each */
        board_apply_move(&b, 1, 1, 1, 2, 'A');
        board_apply_move(&b, 2, 1, 2, 2, 'A');
        board_apply_move(&b, 2, 3, 3, 3, 'A');
        board_apply_move(&b, 2, 4, 3, 4, 'A');
        int r1, c1, r2, c2;
        bot_choose_move(&b, 'B', &r1, &c1, &r2, &c2);
        CHECK(board_apply_move(&b, r1, c1, r2, c2, 'B') == 0);
        for (int r = 0; r < BOX_ROWS; r++)
            for (int c = 0; c < BOX_COLS; c++)
                CHECK(board_box_sides(&b, r, c) <= 2);
    }
}

/* Double-dealing. Rows 0-2 are claimed (A 7, B 8). Row 3 holds:
 *   a chain of 3: boxes (3,0)-(3,2), open at the left border and at the
 *                 bottom of (3,2), so nobody can take it yet;
 *   a chain of 2: boxes (3,3)-(3,4); (3,3) has 3 sides, (3,4) has 2.
 * No safe line is left. Taking the 2 boxes would force the bot to open the
 * chain of 3 (10-10 tie). The bot should instead draw the bottom of (3,4),
 * 4 4 4 5: the human takes 2 boxes with one line and must then open the
 * chain of 3 for the bot (B wins 11-9). */
static void test_double_deal(void) {
    Board b; board_init(&b);
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++) b.h[r][c] = 1;
    for (int r = 0; r < DOT_ROWS - 1; r++)
        for (int c = 0; c < DOT_COLS; c++) b.v[r][c] = 1;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < BOX_COLS; c++) {
            b.box[r][c] = ((r * BOX_COLS + c) % 2) ? 'A' : 'B';
            b.score[b.box[r][c] == 'A' ? 0 : 1]++;
        }
    /* the 6 lines still open */
    b.v[3][0] = 0; b.v[3][1] = 0; b.v[3][2] = 0; b.h[4][2] = 0;  /* chain of 3 */
    b.v[3][4] = 0; b.h[4][4] = 0;                                 /* chain of 2 */

    CHECK(board_score(&b, 'A') == 7 && board_score(&b, 'B') == 8);
    CHECK(board_box_sides(&b, 3, 3) == 3 && board_box_sides(&b, 3, 4) == 2);
    CHECK(board_box_sides(&b, 3, 0) == 2 && board_box_sides(&b, 3, 2) == 2);

    int r1, c1, r2, c2;
    bot_choose_move(&b, 'B', &r1, &c1, &r2, &c2);
    CHECK(r1 == 4 && c1 == 4 && r2 == 4 && c2 == 5);
}

/* Same position, but the other chain is a single box: giving 2 away to win
 * back 1 is a bad trade, so the bot just captures. */
static void test_no_double_deal_for_short_chain(void) {
    Board b; board_init(&b);
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < DOT_COLS - 1; c++) b.h[r][c] = 1;
    for (int r = 0; r < DOT_ROWS - 1; r++)
        for (int c = 0; c < DOT_COLS; c++) b.v[r][c] = 1;
    for (int r = 0; r < BOX_ROWS; r++)
        for (int c = 0; c < BOX_COLS; c++) {
            if (r == 3 && (c == 0 || c >= 3)) continue; /* (3,0) (3,3) (3,4) free */
            b.box[r][c] = ((r * BOX_COLS + c) % 2) ? 'A' : 'B';
            b.score[b.box[r][c] == 'A' ? 0 : 1]++;
        }
    b.v[3][0] = 0; b.h[4][0] = 0;                      /* single corner box (3,0): 2 sides */
    b.v[3][4] = 0; b.h[4][4] = 0;                      /* chain of 2 as before */

    int r1, c1, r2, c2;
    bot_choose_move(&b, 'B', &r1, &c1, &r2, &c2);
    CHECK(board_apply_move(&b, r1, c1, r2, c2, 'B') >= 1);  /* it captured */
}

int main(void) {
    bot_init(12345);
    srand(12345);
    test_takes_box();
    test_no_third_side();
    test_double_deal();
    test_no_double_deal_for_short_chain();
    test_many_games();
    if (failures == 0) printf("All bot tests passed.\n");
    return failures != 0;
}
