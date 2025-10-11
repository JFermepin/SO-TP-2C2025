#include "../include/comunicacion.h"
#include "../include/planificadores.h"

void enviar_query_a_worker(t_worker* worker, t_query* query) {
    log_trace(logger_master, "Construyendo paquete para enviar Query %d al Worker %d", 
              query->id, worker->worker_id);
    
    // Crear paquete 
    t_paquete* paquete = crear_paquete(ENVIAR_QUERY);
    cargar_int_al_buffer(paquete->buffer, query->id);
    cargar_int_al_buffer(paquete->buffer, query->pc);
    cargar_string_al_buffer(paquete->buffer, query->path_archivo);
    log_trace(logger_master, "Agregado path: %s ", query->path_archivo);
    
    // Enviar paquete al worker
    enviar_paquete(paquete, worker->fd_worker);
    log_info(logger_master, "## Se envia la Query %d (%d) del Worker %d", 
             query->id, query->prioridad, worker-> worker_id);
    // Limpiar memoria
    destruir_paquete(paquete);
    
}

void notificar_query_finalizada_error(uint32_t query_id) {
    // Buscar query (puede estar en EXEC o EXIT)
    t_query* query = buscar_query_por_id_en_cola(&cola_exec, query_id);
    if (query == NULL) {
        query = buscar_query_por_id_en_cola(&cola_exit, query_id);
    }  
    t_paquete* paquete = crear_paquete(QUERY_ERROR);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);   
    enviar_paquete(paquete, query->fd_query_control);
    destruir_paquete(paquete);
}

// Enviar lectura del worker al Query Control
void enviar_lectura_a_query_control(uint32_t query_id, t_paquete* lectura) {
    t_query* query = buscar_query_por_id_en_cola(&cola_exec, query_id);
    if (query == NULL) return;
    enviar_paquete(lectura, query->fd_query_control);
    log_trace(logger_master, "Lectura reenviada a Query Control de Query %d", query_id);
    destruir_paquete(lectura);
}

// Notificar que la query terminó
void notificar_query_finalizada_ok(uint32_t query_id) {
    t_query* query = buscar_query_por_id_en_cola(&cola_exit, query_id);
    if (query == NULL) return;
    
    t_paquete* paquete = crear_paquete(QUERY_COMPLETADA);
    enviar_paquete(paquete, query->fd_query_control);
    destruir_paquete(paquete);
    log_trace(logger_master, "Query Control notificado: Query %d terminada", query_id);
}
