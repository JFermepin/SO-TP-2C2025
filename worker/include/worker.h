#ifndef WORKER_H_
#define WORKER_H_

#include "gestor_worker.h"
#include "init_worker.h"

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

// Query actual en ejecución
extern t_query_local *query_actual;
extern pthread_mutex_t mutex_query_actual;

#endif