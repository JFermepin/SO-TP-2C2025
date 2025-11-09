#ifndef INIT_QUERY_CONTROL_H_
#define INIT_QUERY_CONTROL_H_

#include "gestor_query_control.h"

int inicializar_query_control(const char *config_path);
int inicializar_logger_query_control();
int inicializar_config_query_control(const char *config_path);

#endif