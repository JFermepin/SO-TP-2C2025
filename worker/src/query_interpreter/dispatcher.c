#include "../include/query_interpreter/dispatcher.h"
#include "../include/worker.h"

void *run_query() {
    bool continuar_ejecutando = true;

    while(continuar_ejecutando) {

        pthread_mutex_lock(&mutex_query_actual);
        // Verificamos si nos desalojaron antes de empezar el ciclo
        if(query_actual == NULL || query_actual->desalojada) {
            continuar_ejecutando = false;
            pthread_mutex_unlock(&mutex_query_actual);
            break; 
        }
        int query_id = query_actual->id;
        int query_pc = query_actual->pc;

        Instruction inst = fetch_next_instruction();

        pthread_mutex_unlock(&mutex_query_actual);

        log_info(logger_worker, "## Query %d: FETCH - Program Counter: %d - %s", query_id, query_pc, inst.raw_op);

        t_opcode resultado = execute_instruction(inst, query_id);

        pthread_mutex_lock(&mutex_query_actual);

        if(query_actual->desalojada) {
            continuar_ejecutando = false;
        }

        if(resultado != OK && query_actual->finalizada) {

            log_info(logger_worker, "## Query %d: Finalizada por error de storage", query_id);
            query_local_destruir(query_actual);
            query_actual = NULL;
            pthread_mutex_unlock(&mutex_query_actual);
            master_notify_end(QUERY_ERROR_STORAGE, resultado, query_id);
            return 0;

        } else if(resultado == OK && query_actual->finalizada) {
            log_info(logger_worker, "## Query %d: Finalizada correctamente", query_id);
            t_opcode resultado_flush = mmu_flush_all(query_id);
            if(resultado_flush != OK) {
                log_error(logger_worker, "## Query %d: Error en flush final antes de completar la query", query_id);
                query_local_destruir(query_actual);
                query_actual = NULL;
                pthread_mutex_unlock(&mutex_query_actual);
                master_notify_end(QUERY_ERROR_STORAGE, resultado_flush, query_id);
                return 0;
            }
            query_local_destruir(query_actual);
            query_actual = NULL;
            pthread_mutex_unlock(&mutex_query_actual);
            master_notify_end(QUERY_FINALIZADA_OK, OK, query_id);
            return 0;

        } else {
            query_actual->pc += 1;
        }
        pthread_mutex_unlock(&mutex_query_actual);
    }

    pthread_mutex_lock(&mutex_query_actual);
    // Guardar datos ANTES de destruir
    int query_id = query_actual->id;
    int query_pc = query_actual->pc;

    // Destruir y limpiar
    query_local_destruir(query_actual);
    query_actual = NULL;
    pthread_mutex_unlock(&mutex_query_actual);
    // Notificar al master con datos guardados
    t_paquete *paquete = crear_paquete(QUERY_DESALOJADA);
    cargar_int_al_buffer(paquete->buffer, query_id);
    cargar_int_al_buffer(paquete->buffer, query_pc);
    enviar_paquete(paquete, *socket_master);
    destruir_paquete(paquete);

    log_info(logger_worker, "## Query %d: Desalojada por pedido del Master", query_id);

    return 0;
}
