#ifndef CLIENTE_H_
#define CLIENTE_H_

#include "../net_utils/net_utils.h"
#include <commons/log.h>
#include <errno.h>
#include <netdb.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int crear_conexion(const char *ip, const char *puerto, t_log *logger);

#endif