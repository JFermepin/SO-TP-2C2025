#ifndef MASTER_H_
#define MASTER_H_

#include "init_master.h"
#include "gestor_master.h"

//Logger y config
t_log* logger_master;
t_config* config_master;

//Variables del config
char* PUERTO_ESCUCHA;
char* ALGORITMO_PLANIFICACION;
char* TIEMPO_AGING;
char* LOG_LEVEL;

//FDs
int fd_master;

#endif