#ifndef MAILBOX_H
#define MAILBOX_H

#include <pthread.h>

/* ---- Implemented by Ramez in mailbox.c (Sprint 3) ---- */

#define MAILBOX_CAP 64   /* more than the 49 lines on the board */

typedef struct {
    pthread_mutex_t lock;       /* protects every field below */
    pthread_cond_t  not_empty;  /* signalled when a move arrives or the link closes */
    int moves[MAILBOX_CAP][4];
    int head, tail, count;
    int closed;                 /* 1 once the opponent disconnected */
    int fd;
} Mailbox;

/* Starts the receiver thread, which reads moves with net_recv_move
 * and puts them in the mailbox. 0 = ok. */
int mailbox_start(Mailbox *mb, int fd, pthread_t *tid);

/* Waits until a move is there and takes the oldest one.
 * 0 = got a move, -1 = the opponent disconnected. */
int mailbox_take(Mailbox *mb, int *r1, int *c1, int *r2, int *c2);

/* Stops the receiver thread and destroys the lock and condition variable. */
void mailbox_stop(Mailbox *mb, pthread_t tid);

#endif
