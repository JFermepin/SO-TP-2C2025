#include "gestor_query_control.h"

void inicializar_conexiones_query_control();
void conectarse_a_master();
void* atender_conexion_master();
void handshake(int);