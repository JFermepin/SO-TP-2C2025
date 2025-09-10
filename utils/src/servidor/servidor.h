#ifndef SERVIDOR_H_
#define SERVIDOR_H_

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include <string.h>
#include <assert.h>
#include <pthread.h>

//TODO
int iniciar_servidor(char*, t_log*);
int esperar_cliente(int, t_log*);
int recibir_operacion(int, t_log*);

#endif