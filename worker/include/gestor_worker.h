#ifndef GESTOR_WORKER_H_
#define GESTOR_WORKER_H_

// Este archivo contiene las definiciones globales de worker.
// SOLO debe incluirse en worker.c. NO incluir en otros modulos 
// para evitar problemas con el linker (multiples defs)

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <pthread.h>
#include "../../utils/src/cliente/cliente.h"
#include "../../utils/src/protocolo/protocolo.h"

//Variables generales
extern int WORKER_ID;

//Logger y config
extern t_log* logger_worker;
extern t_config* config_worker;

//Variables del config
extern char* IP_MASTER;
extern char* PUERTO_MASTER;
extern char* IP_STORAGE;
extern char* PUERTO_STORAGE;
extern char* TAM_MEMORIA;
extern char* RETARDO_MEMORIA;
extern char* ALGORITMO_REEMPLAZO;
extern char* PATH_QUERIES;
extern char* LOG_LEVEL;

//FDs
extern int* socket_storage;
extern int* socket_master;

#endif