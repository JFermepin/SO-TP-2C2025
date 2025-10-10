#ifndef SERVIDOR_H_
#define SERVIDOR_H_

#include "../net_utils/net_utils.h"
#include <arpa/inet.h>
#include <assert.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include <errno.h>
#include <netdb.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int iniciar_servidor(const char *puerto, t_log *logger);
int esperar_cliente(int socket_servidor, t_log *logger);
int recibir_operacion(int socket_cliente, t_log *logger);

#endif