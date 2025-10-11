#include "net_utils.h"

void addr_to_text(const struct sockaddr *sa, socklen_t salen, char *host, size_t hostlen, char *serv, size_t servlen) {
    if(getnameinfo(sa, salen, host, hostlen, serv, servlen, NI_NUMERICHOST | NI_NUMERICSERV) != 0) {
        if(host && hostlen > 0)
            snprintf(host, hostlen, "?");
        if(serv && servlen > 0)
            snprintf(serv, servlen, "?");
    }
}