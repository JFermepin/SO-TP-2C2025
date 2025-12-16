#include "../include/query_interpreter/executor.h"

t_opcode execute_instruction(Instruction inst) {

    t_opcode respuesta = OK;

    switch(inst.opcode) {
    case OP_CREATE:

        log_trace(logger_worker, "## Query %d: Ejecutando CREATE %s:%s", query_actual->id, inst.file, inst.tag);
        respuesta = storage_create(query_actual->id, inst.file, inst.tag);
        break;

    case OP_TRUNCATE:

        log_trace(logger_worker, "## Query %d: Ejecutando TRUNCATE %s:%s a tamaño %s", query_actual->id, inst.file, inst.tag, inst.arg1);
        respuesta = storage_truncate(query_actual->id, inst.file, inst.tag, atoi(inst.arg1));
        break;

    case OP_WRITE:

        log_trace(logger_worker, "## Query %d: Ejecutando WRITE %s:%s en dirección %s con contenido %s", query_actual->id, inst.file, inst.tag, inst.arg1, inst.contenido);
        respuesta = mmu_write(query_actual->id, inst.file, inst.tag, atoi(inst.arg1), inst.contenido);
        break;

    case OP_READ: {

        int leidos = 0;
        void *buffer = malloc(atoi(inst.arg2));

        respuesta = mmu_read(query_actual->id, inst.file, inst.tag, atoi(inst.arg1), atoi(inst.arg2), buffer, &leidos);

        if(respuesta != OK) {
            free(buffer);
            break;
        }

        master_send_read(query_actual->id, inst.file, inst.tag, leidos, buffer);
        free(buffer);

        break;
    }

    case OP_TAG:

        log_trace(logger_worker, "## Query %d: Ejecutando TAG %s:%s -> %s:%s", query_actual->id, inst.file, inst.tag, inst.new_file, inst.new_tag);
        respuesta = storage_tag(query_actual->id, inst.file, inst.tag, inst.new_file, inst.new_tag);
        break;

    case OP_FLUSH:

        log_trace(logger_worker, "## Query %d: Ejecutando FLUSH %s:%s", query_actual->id, inst.file, inst.tag);
        respuesta = mmu_flush(query_actual->id, inst.file, inst.tag);
        break;

    case OP_COMMIT:

        log_trace(logger_worker, "## Query %d: Ejecutando FLUSH antes de COMMIT %s:%s", query_actual->id, inst.file, inst.tag);
        t_opcode respuesta_flush = mmu_flush(query_actual->id, inst.file, inst.tag);

        if(respuesta_flush != OK) {
            respuesta = respuesta_flush;
            log_error(logger_worker, "## Query %d: Error haciendo flush antes de commit. Storage Code: %d", query_actual->id, respuesta_flush);
            break;
        }

        log_trace(logger_worker, "## Query %d: Ejecutando COMMIT %s:%s", query_actual->id, inst.file, inst.tag);
        respuesta = storage_commit(query_actual->id, inst.file, inst.tag);
        break;

    case OP_DELETE:

        log_trace(logger_worker, "## Query %d: Ejecutando DELETE %s:%s", query_actual->id, inst.file, inst.tag);
        respuesta = storage_delete(query_actual->id, inst.file, inst.tag);
        break;

    case OP_END:
        query_actual->finalizada = true;
        break;

    default:
        log_trace(logger_worker, "## Query %d: Instrucción desconocida: %s\n", query_actual->id, inst.raw_op);
        abort();
    }

    if(respuesta != OK) {
        log_error(logger_worker, "## Query %d: Error ejecutando instruccion: %s. Storage Code: %d", query_actual->id, inst.raw_op, respuesta);
        query_actual->finalizada = true;
    } else {
        log_info(logger_worker, "## Query %d: Instrucción realizada: %s", query_actual->id, inst.raw_op);
    }

    return respuesta;
}