#include <sys/socket.h>
#include "mailbox.h"
#include "net.h"

/* Receiver thread: the only writer of the queue. It reads one move at a time
 * from the socket and appends it; when the link closes (or a bad line
 * arrives) it sets `closed` and wakes the main thread. */
static void *receiver(void *arg) {
    Mailbox *mb = arg;
    int m[4];

    while (net_recv_move(mb->fd, &m[0], &m[1], &m[2], &m[3]) == 0) {
        pthread_mutex_lock(&mb->lock);
        if (mb->count < MAILBOX_CAP) {
            for (int i = 0; i < 4; i++)
                mb->moves[mb->tail][i] = m[i];
            mb->tail = (mb->tail + 1) % MAILBOX_CAP;
            mb->count++;
            pthread_cond_signal(&mb->not_empty);
            pthread_mutex_unlock(&mb->lock);
        } else {
            /* the opponent sent more moves than a game can hold: treat as broken */
            pthread_mutex_unlock(&mb->lock);
            break;
        }
    }

    pthread_mutex_lock(&mb->lock);
    mb->closed = 1;
    pthread_cond_broadcast(&mb->not_empty);
    pthread_mutex_unlock(&mb->lock);
    return NULL;
}

int mailbox_start(Mailbox *mb, int fd, pthread_t *tid) {
    mb->head = mb->tail = mb->count = 0;
    mb->closed = 0;
    mb->fd = fd;

    if (pthread_mutex_init(&mb->lock, NULL) != 0)
        return -1;
    if (pthread_cond_init(&mb->not_empty, NULL) != 0) {
        pthread_mutex_destroy(&mb->lock);
        return -1;
    }
    if (pthread_create(tid, NULL, receiver, mb) != 0) {
        pthread_cond_destroy(&mb->not_empty);
        pthread_mutex_destroy(&mb->lock);
        return -1;
    }
    return 0;
}

int mailbox_take(Mailbox *mb, int *r1, int *c1, int *r2, int *c2) {
    int result;

    pthread_mutex_lock(&mb->lock);
    while (mb->count == 0 && !mb->closed)       /* sleeps, no busy waiting */
        pthread_cond_wait(&mb->not_empty, &mb->lock);

    if (mb->count > 0) {                        /* queued moves are delivered first */
        *r1 = mb->moves[mb->head][0];
        *c1 = mb->moves[mb->head][1];
        *r2 = mb->moves[mb->head][2];
        *c2 = mb->moves[mb->head][3];
        mb->head = (mb->head + 1) % MAILBOX_CAP;
        mb->count--;
        result = 0;
    } else {
        result = -1;                            /* empty and closed */
    }
    pthread_mutex_unlock(&mb->lock);
    return result;
}

void mailbox_stop(Mailbox *mb, pthread_t tid) {
    /* wake the receiver if it is blocked in recv(), then wait for it */
    shutdown(mb->fd, SHUT_RDWR);
    pthread_join(tid, NULL);
    pthread_cond_destroy(&mb->not_empty);
    pthread_mutex_destroy(&mb->lock);
}
