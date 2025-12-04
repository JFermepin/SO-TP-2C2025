#include "../include/query_interpreter/executor.h"
#include "../include/conexiones.h"
#include "../include/mmu.h"
#include "../include/types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int execute_instruction(uint32_t query_id, int pc, Instruction inst) {
    log_info("## Query %d: - Instrucción realizada: %s\n", query_id, inst.raw_op);

    switch(inst.opcode) {
    case OP_CREATE:
        storage_create(query_id, inst.file, inst.tag);
        break;

    case OP_TRUNCATE:
        storage_truncate(query_id, inst.file, inst.tag, atoi(inst.arg1));
        break;

    case OP_WRITE:
        mmu_write(query_id, inst.file, inst.tag, atoi(inst.arg1), inst.contenido);
        break;

    case OP_READ: {
        char buffer[1024];
        memset(buffer, 0, sizeof(buffer));
        mmu_read(query_id, inst.file, inst.tag, atoi(inst.arg1), atoi(inst.arg2), buffer);
        // send read result back to master
        master_send_read(query_id, buffer);
        break;
    }

    case OP_TAG:
        storage_tag(query_id, inst.file, inst.tag, inst.new_file, inst.new_tag);
        break;

    case OP_FLUSH:
        mmu_flush(query_id, inst.file, inst.tag);
        break;

    case OP_COMMIT:
        mmu_flush(query_id, inst.file, inst.tag);
        storage_commit(query_id, inst.file, inst.tag);
        break;

    case OP_DELETE:
        mmu_flush(query_id, inst.file, inst.tag);
        storage_delete(query_id, inst.file, inst.tag);
        break;

    case OP_END:
        master_notify_end(query_id);
        return -1;
    default:
        printf("## Query %d: Instrucción desconocida: %s\n", query_id, inst.raw_op);
        return -1;
    }

    return pc + 1;
}