#ifndef GESTOR_QUERY_CONTROL_H_
#define GESTOR_QUERY_CONTROL_H_

// Este archivo contiene las definiciones globales de query control.
// SOLO debe incluirse en query_control.c. NO incluir en otros modulos
// para evitar problemas con el linker (multiples defs)

#include "../../utils/src/cliente/cliente.h"
#include "../../utils/src/protocolo/protocolo.h"
#include <commons/config.h>
#include <commons/log.h>
#include <commons/memory.h>
#include <commons/string.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

// Variables generales
extern char *CONFIG_PATH;
extern char *ARCHIVO_QUERY;
extern int PRIORIDAD;

// Logger y config
extern t_log *logger_query_control;
extern t_config *config_query_control;

// Variables del config
extern char *IP_MASTER;
extern char *PUERTO_MASTER;
extern char *LOG_LEVEL;

// FDs
extern int *socket_master;

#endif