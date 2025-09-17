#ifndef SERVIDOR_H_
#define SERVIDOR_H_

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

// TODO
int iniciar_servidor(char *, t_log *);
int esperar_cliente(int, t_log *);
int recibir_operacion(int, t_log *);

#endif