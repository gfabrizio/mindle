#include "../assets/en.inc"
#include "client.h"
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// Only the resolver/connector runs off the UI thread. It never references a Client.
struct Connection {
    char host[128], port[6];
    bool cancelled, done;
    int fd;
};
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int dial(const struct addrinfo *a) {
    int fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
    if (fd < 0)
        return -1;
    if (fcntl(fd, F_SETFL, O_NONBLOCK) == 0) {
        if (connect(fd, a->ai_addr, a->ai_addrlen) == 0)
            return fd;
        struct pollfd p = {fd, POLLOUT, 0};
        int error = 0;
        socklen_t n = sizeof error;
        if (errno == EINPROGRESS && poll(&p, 1, 6000) > 0 &&
            getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &n) == 0 && !error)
            return fd;
    }
    close(fd);
    return -1;
}
static void *resolve(void *arg) {
    struct Connection *j = arg;
    struct addrinfo hints = {.ai_socktype = SOCK_STREAM, .ai_flags = AI_NUMERICSERV}, *list = NULL;
    int fd = -1;
    if (!getaddrinfo(j->host, j->port, &hints, &list)) {
        for (struct addrinfo *a = list; a && fd < 0; a = a->ai_next) {
            pthread_mutex_lock(&lock);
            bool stop = j->cancelled;
            pthread_mutex_unlock(&lock);
            if (stop)
                break;
            fd = dial(a);
        }
        freeaddrinfo(list);
    }
    pthread_mutex_lock(&lock);
    if (j->cancelled) {
        if (fd >= 0)
            close(fd);
        free(j);
    } else {
        j->fd = fd;
        j->done = true;
    }
    pthread_mutex_unlock(&lock);
    return NULL;
}
bool endpoint(Client *c, const char *address) {
    char host[128], port[6], extra;
    if (sscanf(address, "%127s %5[0123456789] %c", host, port, &extra) != 2 ||
        !strpbrk(address, " \t") || strlen(host) == 127 || atoi(port) < 1 || atoi(port) > 65535)
        return false;
    if (strspn(host, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-_") !=
        strlen(host))
        return false;
    strcpy(c->host, host);
    strcpy(c->port, port);
    return true;
}
void disconnect_client(Client *c) {
    if (c->job) {
        pthread_mutex_lock(&lock);
        if (c->job->done) {
            if (c->job->fd >= 0)
                close(c->job->fd);
            free(c->job);
        } else
            c->job->cancelled = true;
        c->job = NULL;
        pthread_mutex_unlock(&lock);
    }
    if (c->fd >= 0)
        close(c->fd);
    c->fd = -1;
    memset(&c->net, 0, sizeof c->net);
    c->term.utf_left = c->term.ansi = 0;
    if (c->status == ONLINE || c->status == CONNECTING)
        append(&c->term, "\n" TEXT_OFFLINE "\n");
    c->status = OFFLINE;
    memset(c->input, 0, sizeof c->input);
    memset(c->draft, 0, sizeof c->draft);
    memset(c->history, 0, sizeof c->history);
    c->secret = c->shift = c->symbols = c->accents = c->keyboard = c->shortcuts = false;
    c->saved = c->cursor = 0;
}
void connect_client(Client *c) {
    if (!c->host[0] || !c->port[0])
        return;
    c->editing = false;
    signal(SIGPIPE, SIG_IGN);
    disconnect_client(c);
    c->home = false;
    c->keyboard = false;
    memset(&c->term, 0, sizeof c->term);
    struct Connection *j = calloc(1, sizeof *j);
    if (j) {
        strcpy(j->host, c->host);
        strcpy(j->port, c->port);
        pthread_t worker;
        if (!pthread_create(&worker, NULL, resolve, j)) {
            pthread_detach(worker);
            c->job = j;
            c->status = CONNECTING;
            return;
        }
        free(j);
    }
    append(&c->term, TEXT_FAILED);
}
static bool transient(void) { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }
bool pump(Client *c) {
    bool dirty = false;
    if (c->job) {
        pthread_mutex_lock(&lock);
        if (c->job->done) {
            c->fd = c->job->fd;
            free(c->job);
            c->job = NULL;
            c->status = c->fd < 0 ? OFFLINE : ONLINE;
            if (c->fd < 0)
                append(&c->term, TEXT_FAILED);
            dirty = true;
        }
        pthread_mutex_unlock(&lock);
    }
    if (c->fd < 0)
        return dirty;
    Telnet *p = &c->net;
    if (p->used) {
        ssize_t n = send(c->fd, p->pending, p->used, 0);
        if (n < 0 && !transient())
            goto lost;
        if (n > 0) {
            p->used -= n;
            memmove(p->pending, p->pending + n, p->used);
            memset(p->pending + p->used, 0, n);
        }
    }
    for (int i = 0; i < 4; i++) {
        unsigned char buf[2048];
        ssize_t n = recv(c->fd, buf, sizeof buf, 0);
        if (n < 0 && transient())
            break;
        if (n <= 0)
            goto lost;
        receive(c, buf, n);
        dirty = true;
    }
    return dirty;
lost:
    disconnect_client(c);
    return true;
}
