#ifndef INIT_MASTER_H_
#define INIT_MASTER_H_

#include "gestor_master.h"

void inicializar_master(char* archivo_config);
void inicializar_logger_master();
void inicializar_config_master(char* archivo_config);
void inicializar_hilo_planificador();

#endif