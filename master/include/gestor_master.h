#ifndef GESTOR_MASTER_H_
#define GESTOR_MASTER_H_

// Este archivo contiene las definiciones globales de master.
// SOLO debe incluirse en master.c. NO incluir en otros modulos 
// para evitar problemas con el linker (multiples defs)
// ES NECESARIO TENER ESTO REDEFINIDO???

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <pthread.h>
#include "../../utils/src/servidor/servidor.h"
#include "../../utils/src/protocolo/protocolo.h"

//Logger y config
extern t_log* logger_master;
extern t_config* config_master;

//Variables del config
extern char* PUERTO_ESCUCHA;
extern char* ALGORITMO_PLANIFICACION;
extern char* TIEMPO_AGING;
extern char* LOG_LEVEL;

//FDs
extern int fd_master;

#endif