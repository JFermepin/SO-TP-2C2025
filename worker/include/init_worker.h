#ifndef INIT_WORKER_H_
#define INIT_WORKER_H_

#include "conexiones.h"
#include "gestor_worker.h"
#include "mmu.h"
#include "query_interpreter/fetcher.h"
#include "query_interpreter/query_local.h"

int inicializar_worker();
int inicializar_logger_worker();
int inicializar_config_worker();
void liberar_recursos_worker();

#endif