#include <stdio.h>
#include <string.h>
#include "input.h"

#define LINE_MAX_LEN 256

/* Discards the rest of a line that did not fit in the buffer, so an
 * over-long line is not read as several moves. */
static void discard_rest_of_line(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}

int read_move(int *r1, int *c1, int *r2, int *c2) {
    char line[LINE_MAX_LEN];

    if (fgets(line, sizeof line, stdin) == NULL)
        return INPUT_EOF;

    /* buffer full and no newline -> the line was longer than the buffer */
    size_t len = strlen(line);
    if (len == sizeof line - 1 && line[len - 1] != '\n') {
        discard_rest_of_line();
        return INPUT_BAD;
    }

    if (sscanf(line, "%d %d %d %d", r1, c1, r2, c2) == 4)
        return INPUT_OK;
    return INPUT_BAD;
}

int read_mode(int *mode) {
    char line[LINE_MAX_LEN];
    char extra;

    if (fgets(line, sizeof line, stdin) == NULL)
        return INPUT_EOF;

    size_t len = strlen(line);
    if (len == sizeof line - 1 && line[len - 1] != '\n') {
        discard_rest_of_line();
        return INPUT_BAD;
    }

    /* exactly one number: a second token such as "1 x" or "1abc" is rejected */
    if (sscanf(line, "%d %c", mode, &extra) == 1)
        return INPUT_OK;
    return INPUT_BAD;
}

int read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL)
        return INPUT_EOF;

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';
    else if (len == (size_t)size - 1)     /* line did not fit: drop the rest of it */
        discard_rest_of_line();
    return INPUT_OK;
}
