#include "../include/atender_worker.h"
#include "../include/atender_query.h"
#include "../include/comunicacion.h"
#include "../include/estructuras.h"
#include "../include/monitores_sem.h"
#include "../include/planificadores.h"

void *atender_conexion_worker(void *worker_ptr) {

    t_worker *worker = (t_worker *)worker_ptr;
    int fd_worker = worker->fd_worker;

    // Señalizar al planificador que hay worker disponible
    if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        sem_post(contador_workers_disponibles);
    } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        sem_post(contador_prioridades);
    }

    // Bucle principal para atender peticiones del Worker
    while(1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

        if(paquete == NULL) {
            log_error(logger_master, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

        switch(paquete->opcode) {
        case LECTURA_REALIZADA:
            pthread_mutex_lock(&worker->mutex_interno);
            int id_query_actual = worker->query_actual_id;
            pthread_mutex_unlock(&worker->mutex_interno);
            enviar_lectura_a_query_control(id_query_actual, paquete);
            log_info(logger_master, "## Se envia un mensaje de lectura de la Query %d en el Worker %d", id_query_actual, worker->worker_id);
            break;
        case QUERY_FINALIZADA_OK:
            finalizar_query_en_worker(worker->worker_id);
            int query_id;
            extraer_int_de_buffer(paquete->buffer, &query_id);
            log_info(logger_master, "## Se termino la Query %d en el Worker %d", query_id, worker->worker_id);
            notificar_query_finalizada_ok(query_id);
            break;
        case QUERY_ERROR_STORAGE:
            finalizar_query_en_worker(worker->worker_id);
            int query_id_error;
            extraer_int_de_buffer(paquete->buffer, &query_id_error);
            log_error(logger_master, "## Se termino la Query %d en el Worker %d", query_id_error, worker->worker_id);
            notificar_query_finalizada_error_storage(query_id_error, paquete);
            break;
        case QUERY_DESALOJADA:
            procesar_query_desalojada(worker, paquete);
            break;
        default:
            log_info(logger_master, "Operación recibida: %d", paquete->opcode);
            // log_warning(logger_master, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }

        destruir_paquete(paquete);
    }
    // Worker se desconectó - manejar query en ejecución si existe
    eliminar_worker(worker);
    return NULL;
}

void eliminar_worker(t_worker *worker) {
    if(worker == NULL) {
        log_error(logger_master, "Intento de desregistrar worker NULL");
        return;
    }

    pthread_mutex_lock(&worker->mutex_interno);
    bool estaba_ocupado = worker->ocupado;
    uint32_t query_id = worker->query_actual_id;
    int worker_id = worker->worker_id;
    pthread_mutex_unlock(&worker->mutex_interno);

    // Si el worker tenía una query asignada, manejar la situación
    if(estaba_ocupado) {
        log_warning(logger_master, "Worker %d se desconectó mientras ejecutaba Query %d",
                    worker_id, query_id);

        // Buscar y remover la query de la cola EXEC
        t_query *query_interrumpida = buscar_y_remover_query_por_id(&cola_exec, query_id);

        if(query_interrumpida != NULL) {
            // Marcar como error por desconexión
            query_interrumpida->fue_desalojada = true;
            // Establecer timestamp de fin (con error)
            if(query_interrumpida->tiempo_fin_ejecucion != NULL) {
                temporal_destroy(query_interrumpida->tiempo_fin_ejecucion);
            }
            query_interrumpida->tiempo_fin_ejecucion = temporal_create();
            // Mover a cola EXIT (aunque sea con error)
            monitor_push(&cola_exit, query_interrumpida);
            log_error(logger_master, "Query %d movida a EXIT por desconexión del Worker %d",
                      query_id, worker_id);

            notificar_query_finalizada_error_del_worker(query_id);
        } else {
            log_error(logger_master, "No se encontró Query %d en cola EXEC para Worker %d",
                      query_id, worker_id);
        }
        log_info(logger_master, "## Se termino la Query %d en el Worker %d", query_id, worker_id);
        
        eliminar_worker_conectado(worker);
    }
    // Buscar y remover worker de la lista de workers conectados
    bool worker_encontrado = false;

    pthread_mutex_lock(&mutex_workers_conectados);
    for(int i = 0; i < list_size(workers_conectados); i++) {
        t_worker *w = (t_worker *)list_get(workers_conectados, i);
        if(w->worker_id == worker->worker_id) {
            list_remove(workers_conectados, i);
            worker_encontrado = true;
            log_info(logger_master, "Worker %d removido de la lista de workers conectados",
                     worker->worker_id);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_workers_conectados);

    if(!worker_encontrado) {
        log_warning(logger_master, "Worker %d no se encontró en la lista de workers conectados",
                    worker->worker_id);
    }
    // Cerrar socket si está abierto
    if(worker->fd_worker > 0) {
        close(worker->fd_worker);
        log_debug(logger_master, "Socket cerrado para Worker %d", worker->worker_id);
    }
    // Liberar memoria del worker
    int worker_id_temp = worker->worker_id; // Guardar ID antes de liberar
    pthread_mutex_destroy(&worker->mutex_interno);
    free(worker);

    log_trace(logger_master, "Worker %d eliminado completamente. Workers activos: %d",
              worker_id_temp, cantidad_workers_conectados());
}
