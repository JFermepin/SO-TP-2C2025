#ifndef ATENDER_WORKER_H_
#define ATENDER_WORKER_H_

#include "gestor_master.h"

void *atender_conexion_worker(void *worker_ptr);
void eliminar_worker(t_worker* worker);
void notificar_query_error(uint32_t query_id, char* mensaje_error);

#endif