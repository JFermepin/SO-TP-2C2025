#include "../../include/query_interpreter.h/dispatcher.h"
#include "../../include/query_interpreter.h/executor.h"
#include "../../include/query_interpreter.h/fetcher.h"
#include <stdio.h>

void run_query(int worker_id, const char *query_file) {
    int pc = 0;
    int running = 1;

    master_log_query_received(worker_id, query_file);

    while(running && pc >= 0) {
        Instruction instr = fetch_next_instruction(query_file, pc);

        master_log_fetch(worker_id, pc, instr.raw_op);

        pc = execute_instruction(worker_id, pc, instr);

        if(pc < 0) {
            running = 0;
            break;
        }

        if(master_requested_desalojo(worker_id)) {
            master_log_desalojo(worker_id);
            mmu_flush_all();
            break;
        }
    }
}
