#include "gestor_master.h"

void inicializar_conexiones_master();
void gestionar_clientes();
void* atender_conexion_worker(void*);
void* atender_conexion_query_control(void*);
