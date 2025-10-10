#include "../include/atender_worker.h"
#include "../include/estructuras.h"
#include "../include/monitores_sem.h"

void *atender_conexion_worker(void *worker_ptr) {

    t_worker *worker = (t_worker*)worker_ptr;
    int fd_worker = worker -> fd_worker;

    // Intentar asignar query inmediatamente si hay alguna esperando
    asignar_query_a_worker_disponible();
    // Bucle principal para atender peticiones del Worker
    while (1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

        if (paquete == NULL) {
            log_error(logger_master, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

        switch (paquete->codigo_operacion) {
        case WORKER_LISTO:
            // Worker está listo para recibir una nueva query
            procesar_worker_listo(worker);
            break;
            
        case LECTURA_REALIZADA:
            // Worker envía resultado de una lectura
            procesar_lectura_worker(worker, paquete);
            break;
            
        case QUERY_FINALIZADA_OK:
            // Worker terminó la query exitosamente
            procesar_query_finalizada_ok(worker, paquete);
            break;
            
        case QUERY_FINALIZADA_ERROR:
            // Worker terminó la query con error
            procesar_query_finalizada_error(worker, paquete);
            break;
        default:
            log_info(logger_master, "Operación recibida: %d", paquete->codigo_operacion);
            // log_warning(logger_master, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }

        destruir_paquete(paquete);
    }
    // Worker se desconectó - manejar query en ejecución si existe
    eliminar_worker(worker);

    close(fd_worker);
    log_info(logger_master, "Conexión cerrada con Worker."); // Aca agregar el ID del Worker
    return NULL;
}

void eliminar_worker(t_worker* worker) {
    if (worker == NULL) {
        log_error(logger_master, "Intento de desregistrar worker NULL");
        return;
    }   
    // Si el worker tenía una query asignada, manejar la situación
    if (worker->ocupado) {
        uint32_t query_id = worker->query_actual_id;
        
        log_warning(logger_master, "Worker %d se desconectó mientras ejecutaba Query %d", 
                   worker->worker_id, query_id);
        
        // Buscar y remover la query de la cola EXEC
        t_query* query_interrumpida = buscar_y_remover_query_por_id(&cola_exec, query_id);

        if (query_interrumpida != NULL) {
            // Marcar como error por desconexión
            query_interrumpida->fue_desalojada = true;
            
            // Establecer timestamp de fin (con error)
            if (query_interrumpida->tiempo_fin_ejecucion != NULL) {
                temporal_destroy(query_interrumpida->tiempo_fin_ejecucion);
            }
            query_interrumpida->tiempo_fin_ejecucion = temporal_create();
            
            // Mover a cola EXIT (aunque sea con error)
            monitor_push(&cola_exit, query_interrumpida);
            
            log_error(logger_master, "Query %d movida a EXIT por desconexión del Worker %d", 
                     query_id, worker->worker_id);
            
            // TODO: Notificar error al Query Control
            // notificar_query_error(query_id, "Worker desconectado durante ejecución");
        } else {
            log_error(logger_master, "No se encontró Query %d en cola EXEC para Worker %d", 
                     query_id, worker->worker_id);
        }
        
        // Decrementar nivel de multiprocesamiento
        disminuirNivelMultiprocesamiento();
    }
    // Buscar y remover worker de la lista de workers conectados
    bool worker_encontrado = false;
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* w = (t_worker*)list_get(workers_conectados, i);
        if (w->worker_id == worker->worker_id) {
            list_remove(workers_conectados, i);
            worker_encontrado = true;
            log_info(logger_master, "Worker %d removido de la lista de workers conectados", 
                    worker->worker_id);
            break;
        }
    }
    if (!worker_encontrado) {
        log_warning(logger_master, "Worker %d no se encontró en la lista de workers conectados", 
                   worker->worker_id);
    }
    // Cerrar socket si está abierto
    if (worker->fd_worker > 0) {
        close(worker->fd_worker);
        log_debug(logger_master, "Socket cerrado para Worker %d", worker->worker_id);
    }
    // Liberar memoria del worker
    free(worker);
    
    log_trace(logger_master, "Worker %d eliminado completamente. Workers activos: %d", 
             worker->worker_id, list_size(workers_conectados));
}

void notificar_query_error(uint32_t query_id, char* mensaje_error) {
    // Buscar query (puede estar en EXEC o EXIT)
    t_query* query = buscar_query_por_id_en_cola(&cola_exec, query_id);
    if (query == NULL) {
        query = buscar_query_por_id_en_cola(&cola_exit, query_id);
    }
    
    if (query == NULL) {
        log_error(logger_master, "No se encontró Query %d para notificar error", query_id);
        return;
    }
    
    t_paquete* paquete = crear_paquete(QUERY_ERROR);
    agregar_a_paquete(paquete, &query_id, sizeof(uint32_t));
    
    uint32_t mensaje_length = strlen(mensaje_error) + 1;
    agregar_a_paquete(paquete, &mensaje_length, sizeof(uint32_t));
    agregar_a_paquete(paquete, mensaje_error, mensaje_length);
    
    enviar_paquete(paquete, query->fd_query_control);
    destruir_paquete(paquete);
    
    log_error(logger_master, "Query Control notificado: Query %d falló - %s", query_id, mensaje_error);
}

