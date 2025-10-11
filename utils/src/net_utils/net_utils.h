#ifndef NET_UTILS_H
#define NET_UTILS_H

#include <netdb.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>

void addr_to_text(const struct sockaddr *sa, socklen_t salen, char *host, size_t hostlen, char *serv, size_t servlen);

#endif