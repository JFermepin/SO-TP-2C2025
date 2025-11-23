#include "gestor_worker.h"

int inicializar_conexiones_worker();
int conectarse_a_storage();
int conectarse_a_master();
void *atender_conexion_storage();
void *atender_conexion_master();
int handshake(int);