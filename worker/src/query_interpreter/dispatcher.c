#include "../include/query_interpreter/dispatcher.h"

void *run_query() {

    while(!query_actual->desalojada) {

        Instruction inst = fetch_next_instruction();

        log_info(logger_worker, "## Query %d: FETCH - Program Counter: %d - %s", query_actual->id, query_actual->pc, inst.raw_op);

        t_opcode resultado = execute_instruction(inst);

        int query_id = query_actual->id;
        
        if(resultado != OK && query_actual->finalizada) {

            log_info(logger_worker, "## Query %d: Finalizada por error de storage", query_actual->id);
            query_local_destruir(query_actual);
            query_actual = NULL;
            master_notify_end(QUERY_ERROR_STORAGE, resultado, query_id);
            return 0;

        } else if(resultado == OK && query_actual->finalizada) {
            log_info(logger_worker, "## Query %d: Finalizada correctamente", query_actual->id);
            t_opcode resultado_flush = mmu_flush_all(query_actual->id);
            if(resultado_flush != OK) {
                log_error(logger_worker, "## Query %d: Error en flush final antes de completar la query", query_actual->id);
                query_local_destruir(query_actual);
                query_actual = NULL;
                master_notify_end(QUERY_ERROR_STORAGE, resultado_flush, query_id);
                return 0;
            }
            query_local_destruir(query_actual);
            query_actual = NULL;
            master_notify_end(QUERY_FINALIZADA_OK, OK, query_id);
            return 0;

        } else {
            query_actual->pc += 1;
        }
    }

    // Guardar datos ANTES de destruir
    int query_id = query_actual->id;
    int query_pc = query_actual->pc;
    
    // Destruir y limpiar
    query_local_destruir(query_actual);
    query_actual = NULL;

    // Notificar al master con datos guardados
    t_paquete *paquete = crear_paquete(QUERY_DESALOJADA);
    cargar_int_al_buffer(paquete->buffer, query_id);
    cargar_int_al_buffer(paquete->buffer, query_pc);
    enviar_paquete(paquete, *socket_master);
    destruir_paquete(paquete);
    
    log_info(logger_worker, "## Query %d: Desalojada por pedido del Master", query_id);
    
    return 0;
}
