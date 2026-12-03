/* The bot (Sprint 2). Every turn it checks four rules in order:
 *   1. Double-dealing  - endgame trick that keeps control of the long chains
 *   2. Capture         - take a box that has 3 sides
 *   3. Safe line       - a random line that gives nothing away
 *   4. Smallest sacrifice - when every line gives boxes away, give the fewest
 * It never prints and never changes the real board: to try a move it works
 * on a copy (Board t = *b; the Board struct has no pointers).
 */
#include <stdlib.h>
#include "bot.h"

/* ---- Lines ----
 * The 49 lines are numbered 0..48:
 *   0..24  horizontal h[r][c], joins dots (r,c)-(r,c+1)   (5 rows x 5)
 *   25..48 vertical   v[r][c], joins dots (r,c)-(r+1,c)   (4 rows x 6)
 */
#define NUM_H     (DOT_ROWS * (DOT_COLS - 1))
#define NUM_V     ((DOT_ROWS - 1) * DOT_COLS)
#define NUM_LINES (NUM_H + NUM_V)

/* Turns a line number into its two dots. */
static void line_dots(int line, int *r1, int *c1, int *r2, int *c2) {
    if (line < NUM_H) {
        *r1 = line / (DOT_COLS - 1);
        *c1 = line % (DOT_COLS - 1);
        *r2 = *r1;
        *c2 = *c1 + 1;
    } else {
        line -= NUM_H;
        *r1 = line / DOT_COLS;
        *c1 = line % DOT_COLS;
        *r2 = *r1 + 1;
        *c2 = *c1;
    }
}

static int line_drawn(const Board *b, int line) {
    if (line < NUM_H)
        return b->h[line / (DOT_COLS - 1)][line % (DOT_COLS - 1)];
    line -= NUM_H;
    return b->v[line / DOT_COLS][line % DOT_COLS];
}

/* The (up to 2) boxes a line touches. Returns how many, writes their (r,c). */
static int line_boxes(int line, int br[2], int bc[2]) {
    int n = 0, r, c;
    if (line < NUM_H) {
        r = line / (DOT_COLS - 1);
        c = line % (DOT_COLS - 1);
        if (r > 0)        { br[n] = r - 1; bc[n] = c; n++; }   /* box above */
        if (r < BOX_ROWS) { br[n] = r;     bc[n] = c; n++; }   /* box below */
    } else {
        line -= NUM_H;
        r = line / DOT_COLS;
        c = line % DOT_COLS;
        if (c > 0)        { br[n] = r; bc[n] = c - 1; n++; }   /* box left  */
        if (c < BOX_COLS) { br[n] = r; bc[n] = c;     n++; }   /* box right */
    }
    return n;
}

/* The 4 sides of box (r,c) as line numbers: top, bottom, left, right. */
static void box_lines(int r, int c, int out[4]) {
    out[0] = r * (DOT_COLS - 1) + c;
    out[1] = (r + 1) * (DOT_COLS - 1) + c;
    out[2] = NUM_H + r * DOT_COLS + c;
    out[3] = NUM_H + r * DOT_COLS + c + 1;
}

/* The box on the other side of `line` from box (r,c). 0 if the line is on
 * the border (no box there), 1 otherwise. */
static int other_box(int line, int r, int c, int *orow, int *ocol) {
    int br[2], bc[2];
    int n = line_boxes(line, br, bc);
    for (int i = 0; i < n; i++)
        if (br[i] != r || bc[i] != c) {
            *orow = br[i];
            *ocol = bc[i];
            return 1;
        }
    return 0;
}

/* Draws a line on a copy of the board (the copy, never the real one). */
static int apply_line(Board *t, int line, char player) {
    int r1, c1, r2, c2;
    line_dots(line, &r1, &c1, &r2, &c2);
    return board_apply_move(t, r1, c1, r2, c2, player);
}

/* A capturing line completes at least one box. */
static int is_capture(const Board *b, int line) {
    int br[2], bc[2];
    int n = line_boxes(line, br, bc);
    for (int i = 0; i < n; i++)
        if (board_box_sides(b, br[i], bc[i]) == 3)
            return 1;
    return 0;
}

/* A safe line only touches boxes with 0 or 1 sides, so it gives nothing away. */
static int is_safe(const Board *b, int line) {
    int br[2], bc[2];
    int n = line_boxes(line, br, bc);
    for (int i = 0; i < n; i++)
        if (board_box_sides(b, br[i], bc[i]) >= 2)
            return 0;
    return 1;
}

/* Picks one entry of list[0..n-1] at random (n > 0). */
static int pick(const int *list, int n) {
    return list[rand() % n];
}

/* How many boxes the player to move can take right now by capturing
 * greedily until no capture is left. Works on its own copy. */
static int greedy_captures(const Board *b, char player) {
    Board t = *b;
    int taken = 0, found = 1;
    while (found) {
        found = 0;
        for (int line = 0; line < NUM_LINES; line++)
            if (!line_drawn(&t, line) && is_capture(&t, line)) {
                taken += apply_line(&t, line, player);
                found = 1;
            }
    }
    return taken;
}

/* Boxes the opponent gets if `me` draws `line` (assumes it captures nothing). */
static int sacrifice(const Board *b, int line, char me) {
    Board t = *b;
    apply_line(&t, line, me);
    return greedy_captures(&t, me == 'A' ? 'B' : 'A');
}

/* Smallest number of boxes the player to move must give away (rule 4's cost). */
static int min_sacrifice(const Board *b, char player) {
    int best = TOTAL_BOXES + 1;
    for (int line = 0; line < NUM_LINES; line++)
        if (!line_drawn(b, line)) {
            int s = sacrifice(b, line, player);
            if (s < best)
                best = s;
        }
    return best;
}

/* Rule 1 helper. Looks for the last 2 boxes of a chain:
 *   box X has 3 sides; its open side L1 leads to box Y with 2 sides;
 *   Y's other open side L2 is on the border or leads to a box with 0-1 sides.
 * If found, writes L1 (the capture) and L2 (the double-dealing line). */
static int find_last_two(const Board *b, int x_r, int x_c, int *l1, int *l2) {
    int sides[4], open1 = -1;
    box_lines(x_r, x_c, sides);
    for (int i = 0; i < 4; i++)
        if (!line_drawn(b, sides[i]))
            open1 = sides[i];

    int y_r, y_c;
    if (!other_box(open1, x_r, x_c, &y_r, &y_c) ||
        b->box[y_r][y_c] != EMPTY_BOX || board_box_sides(b, y_r, y_c) != 2)
        return 0;

    int open2 = -1;
    box_lines(y_r, y_c, sides);
    for (int i = 0; i < 4; i++)
        if (!line_drawn(b, sides[i]) && sides[i] != open1)
            open2 = sides[i];

    int z_r, z_c;
    if (other_box(open2, y_r, y_c, &z_r, &z_c) &&
        board_box_sides(b, z_r, z_c) >= 2)
        return 0;                       /* the chain goes on: not the last two */

    *l1 = open1;
    *l2 = open2;
    return 1;
}

/* Rule 1: double-dealing. Only used when no safe line is left and every
 * capture on the board is the start of such a "last two" pair. Instead of
 * taking the 2 boxes, the bot draws L2: the human gets both boxes with one
 * line but then has to open the next chain for the bot. Worth it only when
 * that next chain has 3 or more boxes. Returns the line, or -1. */
static int double_deal(const Board *b, char me) {
    for (int line = 0; line < NUM_LINES; line++)
        if (!line_drawn(b, line) && is_safe(b, line))
            return -1;                  /* not the endgame yet */

    int candidate = -1, l1 = -1;
    for (int r = 0; r < BOX_ROWS; r++)
        for (int c = 0; c < BOX_COLS; c++) {
            if (b->box[r][c] != EMPTY_BOX || board_box_sides(b, r, c) != 3)
                continue;
            int a, d;
            if (!find_last_two(b, r, c, &a, &d))
                return -1;              /* a free box elsewhere: capture it first */
            if (candidate != -1)
                return -1;              /* more than one pair: keep it simple */
            candidate = d;
            l1 = a;
        }
    if (candidate == -1)
        return -1;

    /* Pretend the human took the 2 boxes, then see what they must open next. */
    char human = me == 'A' ? 'B' : 'A';
    Board t = *b;
    apply_line(&t, candidate, me);
    if (apply_line(&t, l1, human) != 2 || board_game_over(&t))
        return -1;
    return min_sacrifice(&t, human) >= 3 ? candidate : -1;
}

void bot_init(unsigned int seed) {
    srand(seed);
}

void bot_choose_move(const Board *b, char me, int *r1, int *c1, int *r2, int *c2) {
    int list[NUM_LINES], n = 0, line;

    /* 1. Double-dealing */
    line = double_deal(b, me);

    /* 2. Capture */
    if (line < 0) {
        for (int i = 0; i < NUM_LINES; i++)
            if (!line_drawn(b, i) && is_capture(b, i))
                list[n++] = i;
        if (n > 0)
            line = pick(list, n);
    }

    /* 3. Safe line */
    if (line < 0) {
        n = 0;
        for (int i = 0; i < NUM_LINES; i++)
            if (!line_drawn(b, i) && is_safe(b, i))
                list[n++] = i;
        if (n > 0)
            line = pick(list, n);
    }

    /* 4. Smallest sacrifice */
    if (line < 0) {
        int best = TOTAL_BOXES + 1;
        n = 0;
        for (int i = 0; i < NUM_LINES; i++) {
            if (line_drawn(b, i))
                continue;
            int s = sacrifice(b, i, me);
            if (s < best) {
                best = s;
                n = 0;
            }
            if (s == best)
                list[n++] = i;
        }
        line = pick(list, n);
    }

    line_dots(line, r1, c1, r2, c2);
}
