#ifndef DISPATCHER_H
#define DISPATCHER_H

#include "../gestor_worker.h"
#include "../mmu.h"
#include "../types.h"
#include "executor.h"
#include "fetcher.h"
#include "query_local.h"

extern bool detener_ejecucion_flag;

void *run_query();

#endif
