#ifndef INIT_WORKER_H_
#define INIT_WORKER_H_

#include "gestor_worker.h"

int inicializar_worker();
int inicializar_logger_worker();
int inicializar_config_worker();
void liberar_recursos_worker();

#endif