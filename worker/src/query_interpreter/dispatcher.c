#include "../include/query_interpreter/dispatcher.h"
#include "../include/mmu.h"
#include "../include/query_interpreter/executor.h"
#include "../include/query_interpreter/fetcher.h"
#include "../include/query_interpreter/query_local.h"
#include "../include/types.h"
#include <stdio.h>

// extern int master_requested_desalojo(uint32_t query_id);
// extern void master_notify_end_compressed(uint32_t query_id);

void run_query(t_query_local *query) {
    if(!query)
        return;
    uint32_t qid = query->id;
    char *path = query->path_archivo;

    log_info(logger_worker, "## Query %d: Se recibe la Query. El path de operaciones es: %s",
           qid, path);

    while(query->pc >= 0) {
        Instruction inst = fetch_next_instruction(path, query->pc);

        log_info(logger_worker, "## Query %d: FETCH - Program Counter: %d - %s",
               qid, query->pc, inst.raw_op);
            
        // Chequear si se llegó al final del archivo
        if(inst.opcode == OP_END) {
            log_info(logger_worker, "## Query %d: Fin del archivo de instrucciones alcanzado.", qid);
            break;
        }

        int next = execute_instruction(qid, query->pc, inst);
        query->pc = next;

        if(query->pc < 0) {
            printf("## Query %d: Finalizada ejecución local.\n", qid);
            break;
        }

        if(query->desalojada) {
            printf("## Query %d: Desalojada por pedido del Master\n", qid);
            mmu_flush_all(qid);
            query->desalojada = false;
            break;
        }
    }
}
