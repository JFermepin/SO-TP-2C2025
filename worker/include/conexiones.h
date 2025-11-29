#include "gestor_worker.h"

void inicializar_conexiones_worker();
void conectarse_a_storage();
void conectarse_a_master();
void *atender_conexion_storage();
void *atender_conexion_master();
void handshake(int);

void manejar_enviar_query(t_paquete *paquete);
void manejar_desalojo_query(void);
