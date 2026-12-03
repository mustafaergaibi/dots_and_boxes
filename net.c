/* PLACEHOLDER implementation of net.h so the menu and mailbox can be tested.
 * Mustafa's real net.c replaces this file. */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "net.h"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

int net_host(int port) {
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0)
        return -1;

    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short) port);

    if (bind(listener, (struct sockaddr *)&addr, sizeof addr) < 0 ||
        listen(listener, 1) < 0) {
        close(listener);
        return -1;
    }

    int fd = accept(listener, NULL, NULL);   /* waits for the opponent */
    close(listener);
    return fd;
}

int net_join(const char *ip, int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short) port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1 ||
        connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int net_send_move(int fd, int r1, int c1, int r2, int c2) {
    char line[64];
    int len = snprintf(line, sizeof line, "%d %d %d %d\n", r1, c1, r2, c2);

    int sent = 0;
    while (sent < len) {                     /* send() may write only part */
        ssize_t n = send(fd, line + sent, (size_t)(len - sent), MSG_NOSIGNAL);
        if (n <= 0)
            return -1;
        sent += (int)n;
    }
    return 0;
}

int net_recv_move(int fd, int *r1, int *c1, int *r2, int *c2) {
    char line[64];
    int len = 0;

    /* TCP is a byte stream: read until '\n' before parsing */
    for (;;) {
        char ch;
        ssize_t n = recv(fd, &ch, 1, 0);
        if (n <= 0)
            return -1;                       /* closed or error */
        if (ch == '\n')
            break;
        if (len < (int)sizeof line - 1)
            line[len++] = ch;
        else
            return -1;                       /* absurdly long line */
    }
    line[len] = '\0';

    return sscanf(line, "%d %d %d %d", r1, c1, r2, c2) == 4 ? 0 : -1;
}

void net_close(int fd) {
    close(fd);
}
