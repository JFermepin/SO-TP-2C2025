#include "../include/comunicacion.h"
#include "../include/monitores_sem.h"
#include "../include/planificadores.h"

// WORKER
void enviar_query_a_worker(t_worker *worker, t_query *query) {
    log_trace(logger_master, "Construyendo paquete para enviar Query %d al Worker %d",
              query->id, worker->worker_id);

    // Crear paquete
    t_paquete *paquete = crear_paquete(ENVIAR_QUERY);
    cargar_int_al_buffer(paquete->buffer, query->id);
    cargar_int_al_buffer(paquete->buffer, query->pc);
    cargar_string_al_buffer(paquete->buffer, query->archivo_query);
    log_trace(logger_master, "Agregado path: %s ", query->archivo_query);

    // Enviar paquete al worker
    enviar_paquete(paquete, worker->fd_worker);
    // Codigo de operacion enviado
    log_trace(logger_master, "Paquete enviado al Worker %d,", worker->worker_id);
    log_info(logger_master, "## Se envia la Query %d (%d) al Worker %d",
             query->id, query->prioridad, worker->worker_id);
    if(query->fue_desalojada) {
        log_trace(logger_master, "🔄 Query %d REANUDADA en Worker %d desde PC=%d",
                  query->id, worker->worker_id, query->pc);
    }
    // Limpiar memoria
    destruir_paquete(paquete);
}

void enviar_desalojo_a_worker(t_worker *worker, uint32_t query_id) {
    log_info(logger_master, "Solicitando desalojo de Query %d al Worker %d",
             query_id, worker->worker_id);

    // Crear paquete DESALOJAR_QUERY
    t_paquete *paquete = crear_paquete(DESALOJAR_QUERY);
    cargar_int_al_buffer(paquete->buffer, query_id);
    enviar_paquete(paquete, worker->fd_worker);
    destruir_paquete(paquete);
    log_trace(logger_master, "Solicitud de desalojo enviada al Worker %d", worker->worker_id);
}

// Procesar query desalojada desde worker
void procesar_query_desalojada(t_worker *worker, t_paquete *paquete) {
    // Extraer query_id y PC del paquete
    uint32_t query_id;
    uint32_t pc_actual;

    if(extraer_int_de_buffer(paquete->buffer, (int *)&query_id) != 0 ||
       extraer_int_de_buffer(paquete->buffer, (int *)&pc_actual) != 0) {
        log_error(logger_master, "Error al extraer datos de query desalojada del Worker %d", worker->worker_id);
        return;
    }

    // Verificar que el query_id coincide con el worker
    if(query_id != worker->query_actual_id) {
        log_warning(logger_master, "Query ID inconsistente: Worker %d reporta query %d pero tiene asignada query %d",
                    worker->worker_id, query_id, worker->query_actual_id);
    }

    // Buscar la query en EXEC para actualizar su PC
    t_query *query_desalojada = buscar_y_remover_query_por_id(&cola_exec, worker->query_actual_id);
    // Si la query no tiene query control (se desconectó), mover a EXIT directamente
    if(query_desalojada->fd_query_control == -1) {
        t_worker *worker = buscar_worker_por_id(query_desalojada->worker_id);
        if(worker != NULL) {
            worker->ocupado = false;
            worker->query_actual_id = 0;
            worker->prioridad_query_actual = 0;

            // Señalizar al planificador que hay worker disponible
            if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
                sem_post(contador_workers_disponibles);
            } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
                sem_post(contador_prioridades);
            }
        }
        monitor_push(&cola_exit, query_desalojada);
        log_info(logger_master, "## Se desaloja la Query %d del Worker %d - Motivo: DESCONEXION", query_desalojada->id, worker->worker_id);
        return;
    }

    query_desalojada->fue_desalojada = true;
    query_desalojada->pc = pc_actual;
    if(query_desalojada->tiempo_llegada_ready != NULL) {
        temporal_destroy(query_desalojada->tiempo_llegada_ready);
    }
    query_desalojada->tiempo_llegada_ready = temporal_create();
    // Volver a READY
    monitor_push(&cola_ready, query_desalojada);
    log_info(logger_master, "## Se desaloja la Query %d del Worker %d - Motivo: PRIORIDAD", query_desalojada->id, worker->worker_id);
    // Ordenar cola solo si es PRIORIDADES
    if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        monitor_ordenar_por_prioridad(&cola_ready);
    }
    // Tomar la siguiente query de mayor prioridad
    t_query *query_nueva = monitor_pop(&cola_ready);
    if(query_nueva != NULL) {
        ejecutar_query_en_worker(worker, query_nueva); // Asignar nueva query
    } else {
        // No hay queries pendientes, liberar worker
        worker->ocupado = false;
        worker->query_actual_id = -1;
        worker->prioridad_query_actual = -1;

        // Señalar que hay worker disponible para otros planificadores
        if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
            sem_post(contador_workers_disponibles);
        } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
            sem_post(contador_prioridades);
        }
    }
}

// QUERY CONTROL
// Notifica al Query Control que el worker se desconecto y la query finalizo con error
void notificar_query_finalizada_error_del_worker(uint32_t query_id) {
    // Buscar query (puede estar en EXEC o EXIT)
    t_query *query = buscar_query_por_id_en_cola(&cola_exec, query_id);
    if(query == NULL) {
        query = buscar_query_por_id_en_cola(&cola_exit, query_id);
    }
    t_paquete *paquete = crear_paquete(WORKER_DESCONECTADO);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    enviar_paquete(paquete, query->fd_query_control);
    destruir_paquete(paquete);
}

// Enviar lectura del worker al Query Control
void enviar_lectura_a_query_control(uint32_t query_id, t_paquete *lectura) {
    t_query *query = buscar_query_por_id_en_cola(&cola_exec, query_id);
    if(query == NULL)
        return;
    enviar_paquete(lectura, query->fd_query_control);
    log_trace(logger_master, "Lectura reenviada a Query Control de Query %d", query_id);
}

// Notificar que la query terminó al Query Control
void notificar_query_finalizada_ok(uint32_t query_id) {
    t_query *query = buscar_query_por_id_en_cola(&cola_exit, query_id);
    if(query == NULL)
        return;

    t_paquete *paquete = crear_paquete(QUERY_COMPLETADA);
    enviar_paquete(paquete, query->fd_query_control);
    log_trace(logger_master, "Query Control notificado: Query %d terminada", query_id);

    if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        sem_post(contador_workers_disponibles);
    } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        sem_post(contador_prioridades);
    }
}

// Notificar que la query terminó con error al Query Control
void notificar_query_finalizada_error_storage(uint32_t query_id) {
    t_query *query = buscar_query_por_id_en_cola(&cola_exit, query_id);
    if(query == NULL)
        return;

    t_paquete *paquete = crear_paquete(QUERY_ERROR_STORAGE);
    enviar_paquete(paquete, query->fd_query_control);
    log_trace(logger_master, "Query Control notificado: Query %d finalizada con ERROR en Storage", query_id);

    if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        sem_post(contador_workers_disponibles);
    } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        sem_post(contador_prioridades);
    }
}