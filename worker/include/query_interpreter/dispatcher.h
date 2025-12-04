#ifndef DISPATCHER_H
#define DISPATCHER_H

#include "../include/query_interpreter/query_local.h"
#include "../include/types.h"
#include <stdbool.h>
#include "../include/gestor_worker.h"

extern bool detener_ejecucion_flag;

void run_query(t_query_local *query);

#endif
