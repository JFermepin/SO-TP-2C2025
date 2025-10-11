#ifndef ATENDER_WORKER_H_
#define ATENDER_WORKER_H_

#include "gestor_master.h"
#include "estructuras.h"
#include "planificadores.h"

void *atender_conexion_worker(void *worker_ptr);
void eliminar_worker(t_worker* worker);

#endif