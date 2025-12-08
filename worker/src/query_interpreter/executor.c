#include "../include/query_interpreter/executor.h"
#include "../include/conexiones.h"
#include "../include/mmu.h"
#include "../include/types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int execute_instruction(uint32_t query_id, int pc, Instruction inst) {
    log_info(logger_worker, "## Query %d: - Instrucción realizada: %s\n", query_id, inst.raw_op);

    t_opcode respuesta = OK;

    switch(inst.opcode) {
    case OP_CREATE:

        respuesta = storage_create(query_id, inst.file, inst.tag);

        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error creando archivo. Storage Code: %d", query_id, respuesta);
            return -1;
        }

        break;

    case OP_TRUNCATE:

        respuesta = storage_truncate(query_id, inst.file, inst.tag, atoi(inst.arg1));

        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error creando archivo. Storage Code: %d", query_id, respuesta);
            return -1;
        }

        break;

    case OP_WRITE:

        respuesta = mmu_write(query_id, inst.file, inst.tag, atoi(inst.arg1), inst.contenido);

        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error haciendo WRITE. Storage Code: %d", query_id, respuesta);
            return -1;
        }

        break;

    case OP_READ: {

        int bytes_a_leer = atoi(inst.arg2); // Obtenemos el tamaño real a leer
        void *buffer = malloc(bytes_a_leer);

        int leidos = 0;
        respuesta = mmu_read(query_id, inst.file, inst.tag, atoi(inst.arg1), bytes_a_leer, buffer, &leidos);
        
        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error haciendo READ. Storage Code: %d", query_id, respuesta);
            free(buffer);
            return -1;
        }

        master_send_read(query_id, inst.file, inst.tag, leidos, buffer);
        free(buffer);

        break;
    }

    case OP_TAG:

        respuesta = storage_tag(query_id, inst.file, inst.tag, inst.new_file, inst.new_tag);

        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error creando tag. Storage Code: %d", query_id, respuesta);
            return -1;
        }

        break;

    case OP_FLUSH:

        respuesta = mmu_flush(query_id, inst.file, inst.tag);

        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error haciendo flush. Storage Code: %d", query_id, respuesta);
            return -1;
        }

        break;

    case OP_COMMIT:

        t_opcode respuesta_flush = mmu_flush(query_id, inst.file, inst.tag);

        if(respuesta_flush != OK) {
            master_notify_end(query_id, respuesta_flush);
            log_error(logger_worker, "## Query %d: Error haciendo flush antes de commit. Storage Code: %d", query_id, respuesta_flush);
            return -1;
        }

        t_opcode respuesta_commit = storage_commit(query_id, inst.file, inst.tag);

        if(respuesta_commit != OK) {
            master_notify_end(query_id, respuesta_commit);
            log_error(logger_worker, "## Query %d: Error haciendo commit. Storage Code: %d", query_id, respuesta_commit);
            return -1;
        }

        break;

    case OP_DELETE:

        // mmu_flush(query_id, inst.file, inst.tag);
        respuesta = storage_delete(query_id, inst.file, inst.tag);

        if(respuesta != OK) {
            master_notify_end(query_id, respuesta);
            log_error(logger_worker, "## Query %d: Error borrando tag. Storage Code: %d", query_id, respuesta);
            return -1;
        }

        break;

    case OP_END:

        master_notify_end(query_id, QUERY_FINALIZADA_OK);
        return -1;

    default:

        log_trace(logger_worker, "## Query %d: Instrucción desconocida: %s\n", query_id, inst.raw_op);
        return -1;
    }

    return pc + 1;
}