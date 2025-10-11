#ifndef ATENDER_QUERY_H_
#define ATENDER_QUERY_H_

#include "gestor_master.h"
#include "estructuras.h"

void *atender_conexion_query_control(void *query_ptr);
void cancelar_query(uint32_t query_id);
void enviar_lectura_a_query_control(uint32_t query_id, t_paquete* lectura);
void notificar_query_terminada(uint32_t query_id);

#endif