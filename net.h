#ifndef NET_H
#define NET_H

/* ---- Implemented by Mustafa in net.c (Sprint 3) ---- */

#define NET_PORT 5000

/* Waits for one opponent to connect. Returns the connected socket, or -1. */
int net_host(int port);

/* Connects to the host at ip:port. Returns the socket, or -1. */
int net_join(const char *ip, int port);

/* Sends one move as the text line "r1 c1 r2 c2\n". 0 = ok, -1 = error. */
int net_send_move(int fd, int r1, int c1, int r2, int c2);

/* Reads one full line and parses it. 0 = ok, -1 = closed or bad line. */
int net_recv_move(int fd, int *r1, int *c1, int *r2, int *c2);

void net_close(int fd);

#endif
