#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include "gestor_storage.h"

void inicializar_conexiones_storage();
void gestionar_clientes();
void *atender_conexion_worker(void *);
void responder_ok(int);
void responder_error(int);

#endif
