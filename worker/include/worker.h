#ifndef WORKER_H_
#define WORKER_H_

#include "gestor_worker.h"
#include "init_worker.h"

// Variables generales
char *CONFIG_PATH;
int WORKER_ID;
int TAM_PAGINA;

// Logger y config
t_log *logger_worker;
t_config *config_worker;

// Variables del config
char *IP_MASTER;
char *PUERTO_MASTER;
char *IP_STORAGE;
char *PUERTO_STORAGE;
char *TAM_MEMORIA;
char *RETARDO_MEMORIA;
char *ALGORITMO_REEMPLAZO;
char *PATH_QUERIES;
char *LOG_LEVEL;

// FDs
int *socket_storage;
int *socket_master;

// Query actual en ejecución
t_query_local *query_actual;

#endif