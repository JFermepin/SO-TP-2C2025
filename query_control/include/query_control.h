#ifndef QUERY_CONTROL_H_
#define QUERY_CONTROL_H_

#include "gestor_query_control.h"
#include "init_query_control.h"

// Variables generales
char *CONFIG_PATH;
char *ARCHIVO_QUERY;
int PRIORIDAD;

// Logger y config
t_log *logger_query_control;
t_config *config_query_control;

// Variables del config
char *IP_MASTER;
char *PUERTO_MASTER;
char *LOG_LEVEL;

// FDs
int *socket_master;

#endif