#ifndef GESTOR_WORKER_H_
#define GESTOR_WORKER_H_

// Este archivo contiene las declaraciones de las variables globales del worker.
// Solo debe incluirse este archivo en los .c que necesiten acceder a dichas variables para evitar problemas con el linker (multiples defs)
// Las definiciones reales de las variables globales estan en src/worker.c

#include "../../utils/src/cliente/cliente.h"
#include "../../utils/src/protocolo/protocolo.h"
#include <commons/config.h>
#include <commons/log.h>
#include <commons/memory.h>
#include <commons/string.h>
#include <commons/temporal.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Variables generales
extern char *CONFIG_PATH;
extern int WORKER_ID;
extern int TAM_PAGINA;

// Logger y config
extern t_log *logger_worker;
extern t_config *config_worker;

// Variables del config
extern char *IP_MASTER;
extern char *PUERTO_MASTER;
extern char *IP_STORAGE;
extern char *PUERTO_STORAGE;
extern char *TAM_MEMORIA;
extern char *RETARDO_MEMORIA;
extern char *ALGORITMO_REEMPLAZO;
extern char *PATH_QUERIES;
extern char *LOG_LEVEL;

// FDs
extern int *socket_storage;
extern int *socket_master;

// Estructura de la Query Local
typedef struct {
    uint32_t id;
    uint32_t pc;
    char *path_archivo;
    bool activa;
    bool desalojada;
    bool finalizada;
} t_query_local;

// Query actual en ejecución
extern t_query_local *query_actual;

#endif