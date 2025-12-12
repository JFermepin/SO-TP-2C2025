#ifndef COMUNICACION_H_
#define COMUNICACION_H_

#include "estructuras.h"
#include "gestor_master.h"

// Comunicación Master → Worker
void enviar_query_a_worker(t_worker *worker, t_query *query);
void enviar_desalojo_a_worker(t_worker *worker, uint32_t query_id);

// Procesar respuestas de Workers
void procesar_query_desalojada(t_worker *worker, t_paquete *paquete);

// Procesar respuestas de Workers
void procesar_query_desalojada(t_worker *worker, t_paquete *paquete);

// Comunicación Master → Query Control
void enviar_lectura_a_query_control(uint32_t query_id, t_paquete *lectura);
void notificar_query_finalizada_ok(uint32_t query_id);
void notificar_query_finalizada_error(uint32_t query_id);
void notificar_query_finalizada_error_del_worker(uint32_t query_id);
void notificar_query_finalizada_error_storage(uint32_t query_id, t_paquete *paquete_error);

// Utilidades de paquetes
t_paquete *crear_paquete_query(uint32_t query_id, uint32_t pc, char *archivo_query);
t_paquete *crear_paquete_resultado(t_opcode operacion, uint32_t query_id, void *datos);

#endif