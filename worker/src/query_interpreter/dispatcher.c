#include "../include/query_interpreter/dispatcher.h"

void *run_query() {

    while(!query_actual->desalojada) {

        Instruction inst = fetch_next_instruction();

        log_info(logger_worker, "## Query %d: FETCH - Program Counter: %d - %s", query_actual->id, query_actual->pc, inst.raw_op);

        t_opcode resultado = execute_instruction(inst);

        if(resultado != OK && query_actual->finalizada) {

            log_info(logger_worker, "## Query %d: Finalizada por error de storage", query_actual->id);
            master_notify_end(QUERY_ERROR_STORAGE, resultado);
            query_local_destruir(query_actual);
            query_actual = NULL;
            return 0;

        } else if(resultado == OK && query_actual->finalizada) {
            log_info(logger_worker, "## Query %d: Finalizada correctamente", query_actual->id);
            t_opcode resultado_flush = mmu_flush_all(query_actual->id);
            if(resultado_flush != OK) {
                log_error(logger_worker, "## Query %d: Error en flush final antes de completar la query", query_actual->id);
                master_notify_end(QUERY_ERROR_STORAGE, resultado_flush);
                query_local_destruir(query_actual);
                query_actual = NULL;
                return 0;
            }
            master_notify_end(QUERY_FINALIZADA_OK, OK);
            query_local_destruir(query_actual);
            query_actual = NULL;
            return 0;

        } else {
            query_actual->pc += 1;
        }
    }

    query_local_destruir(query_actual);
    master_notify_end(QUERY_DESALOJADA, OK);
    query_actual = NULL;
    log_info(logger_worker, "## Query %d: Desalojada por pedido del Master", query_actual->id);

    return 0;
}
