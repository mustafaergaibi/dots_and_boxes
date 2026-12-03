/* Unit tests for mailbox.c (needs net.c for net_recv_move).
 * A socketpair stands in for the network: we write move lines into one end,
 * the receiver thread reads them from the other end.
 *   gcc -Wall -Wextra -g -pthread -I. tests/test_mailbox.c mailbox.c net.c -o test_mailbox
 */
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "mailbox.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

static void send_text(int fd, const char *s) {
    ssize_t n = write(fd, s, strlen(s));
    (void)n;
}

/* two moves arrive before the main thread reads: both are kept, in order */
static void test_queue_order(void) {
    int sv[2];
    Mailbox mb; pthread_t tid;
    int a, b, c, d;

    CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    CHECK(mailbox_start(&mb, sv[0], &tid) == 0);

    send_text(sv[1], "0 0 0 1\n1 0 1 1\n");
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == 0 && a == 0 && b == 0 && c == 0 && d == 1);
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == 0 && a == 1 && b == 0 && c == 1 && d == 1);

    mailbox_stop(&mb, tid);
    close(sv[0]); close(sv[1]);
}

/* a move split over two writes is still read as one line */
static void test_partial_line(void) {
    int sv[2];
    Mailbox mb; pthread_t tid;
    int a, b, c, d;

    CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    CHECK(mailbox_start(&mb, sv[0], &tid) == 0);

    send_text(sv[1], "2 3 ");
    usleep(50000);
    send_text(sv[1], "2 4\n");
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == 0 && a == 2 && b == 3 && c == 2 && d == 4);

    mailbox_stop(&mb, tid);
    close(sv[0]); close(sv[1]);
}

/* queued moves are delivered first, then -1 once the other side closed */
static void test_disconnect(void) {
    int sv[2];
    Mailbox mb; pthread_t tid;
    int a, b, c, d;

    CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    CHECK(mailbox_start(&mb, sv[0], &tid) == 0);

    send_text(sv[1], "4 4 4 5\n");
    close(sv[1]);
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == 0 && a == 4 && d == 5);
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == -1);
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == -1);   /* stays closed */

    mailbox_stop(&mb, tid);
    close(sv[0]);
}

/* a garbage line closes the mailbox instead of being passed on */
static void test_bad_line(void) {
    int sv[2];
    Mailbox mb; pthread_t tid;
    int a, b, c, d;

    CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    CHECK(mailbox_start(&mb, sv[0], &tid) == 0);

    send_text(sv[1], "hello\n");
    CHECK(mailbox_take(&mb, &a, &b, &c, &d) == -1);

    mailbox_stop(&mb, tid);
    close(sv[0]); close(sv[1]);
}

/* mailbox_stop must not hang when the receiver is blocked waiting for data */
static void test_stop_while_waiting(void) {
    int sv[2];
    Mailbox mb; pthread_t tid;

    CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);
    CHECK(mailbox_start(&mb, sv[0], &tid) == 0);
    usleep(50000);
    mailbox_stop(&mb, tid);
    close(sv[0]); close(sv[1]);
}

int main(void) {
    test_queue_order();
    test_partial_line();
    test_disconnect();
    test_bad_line();
    test_stop_while_waiting();

    if (failures == 0)
        printf("All mailbox tests passed.\n");
    return failures != 0;
}
