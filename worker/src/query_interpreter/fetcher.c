#include "../include/query_interpreter.h/fetcher.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char queries_path[256];

void init_fetcher(const char *path_queries) {
    strncpy(queries_path, path_queries, sizeof(queries_path));
}

Instruction fetch_next_instruction(const char *query_file, int pc) {
    Instruction instr = {OP_UNKNOWN, "", "", ""};
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/%s", queries_path, query_file);

    FILE *f = fopen(file_path, "r");
    if(!f) {
        perror("No se pudo abrir archivo de query");
        instr.opcode = OP_END;
        return instr;
    }

    char line[256];
    int current_line = 0;
    while(fgets(line, sizeof(line), f)) {
        if(current_line == pc) {
            // parsear la línea
            sscanf(line, "%s %s %s", instr.raw_op, instr.arg1, instr.arg2);
            instr.opcode = decode_opcode(instr.raw_op);
            break;
        }
        current_line++;
    }
    fclose(f);
    return instr;
}
