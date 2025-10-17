#include <stdio.h>
#include <string.h>
#include "executor.h"
#include "mmu.h"


int execute_instruction(int worker_id, int pc, Instruction instr) {
    switch(instr.opcode) {
        case OP_CREATE:
            storage_create(instr.arg1); 
            break;

        case OP_TRUNCATE:
            storage_truncate(instr.arg1, atoi(instr.arg2));
            break;

        case OP_WRITE:
            mmu_write(instr.arg1, atoi(instr.arg2), instr.arg3);
            break;

        case OP_READ: {
            char buffer[128];
            mmu_read(instr.arg1, atoi(instr.arg2), atoi(instr.arg3), buffer);
            master_send_read(worker_id, buffer);
            break;
        }

        case OP_TAG:
            storage_tag(instr.arg1, instr.arg2);
            break;

        case OP_COMMIT:
            storage_commit(instr.arg1);
            mmu_flush(instr.arg1);
            storage_commit(instr.arg1);
            break;

        case OP_FLUSH:
            mmu_flush(instr.arg1);
            break;

        case OP_DELETE:
            storage_delete(instr.arg1);
            break;

        case OP_END:
            master_notify_end(worker_id);
            return -1; 
            break;

        default:
            printf("Instrucción desconocida: %s\n", instr.raw_op);
            return -1;
    }

    return pc + 1;
}
