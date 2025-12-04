#include "../include/query_interpreter/fetcher.h"
#include "../include/types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char queries_path[256];

void init_fetcher(const char *path_queries) {
    if(path_queries)
        strncpy(queries_path, path_queries, sizeof(queries_path) - 1);
    queries_path[sizeof(queries_path) - 1] = '\0';
}

static void split_filetag(const char *filetag, char *file, char *tag) {
    char tmp[128];
    strncpy(tmp, filetag, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    char *p = strchr(tmp, ':');
    if(p) {
        *p = '\0';
        strncpy(file, tmp, 64);
        strncpy(tag, p + 1, 32);
    } else {
        strncpy(file, tmp, 64);
        tag[0] = '\0';
    }
}

static Instruction parse_instruction(char *line) {
    Instruction inst;
    memset(&inst, 0, sizeof(Instruction));

    char op[32] = {0};
    char p1[128] = {0}, p2[128] = {0}, p3[256] = {0}, p4[128] = {0};
    int args = sscanf(line, "%31s %127s %127s %255s %127s", op, p1, p2, p3, p4);

    inst.opcode = decode_opcode(op);
    strncpy(inst.raw_op, op, sizeof(inst.raw_op) - 1);

    if(inst.opcode == OP_END)
        return inst;

    if(args >= 2)
        split_filetag(p1, inst.file, inst.tag);

    switch(inst.opcode) {
    case OP_TRUNCATE:
        strncpy(inst.arg1, p2, sizeof(inst.arg1) - 1);
        break;
    case OP_WRITE:
        strncpy(inst.arg1, p2, sizeof(inst.arg1) - 1); // direccion
        strncpy(inst.contenido, p3, sizeof(inst.contenido) - 1);
        break;
    case OP_READ:
        strncpy(inst.arg1, p2, sizeof(inst.arg1) - 1); // direccion
        strncpy(inst.arg2, p3, sizeof(inst.arg2) - 1); // tamaño
        break;
    case OP_TAG:
        split_filetag(p2, inst.new_file, inst.new_tag);
        break;
    default:
        break;
    }
    return inst;
}

Instruction fetch_next_instruction(const char *script_name, int pc) {
    Instruction inst;
    memset(&inst, 0, sizeof(Instruction));
    char file_path[512];
    
    // Si script_name ya es una ruta absoluta, usarla directamente
    if(script_name[0] == '/') {
        snprintf(file_path, sizeof(file_path), "%s", script_name);
    } else {
        // Si es relativa, concatenar con queries_path
        snprintf(file_path, sizeof(file_path), "%s/%s", queries_path, script_name);
    }

    FILE *f = fopen(file_path, "r");
    if(!f) {
        inst.opcode = OP_END;
        return inst;
    }

    char line[512];
    int current = 0;
    while(fgets(line, sizeof(line), f)) {
        if(current == pc) {
            line[strcspn(line, "\r\n")] = '\0';
            inst = parse_instruction(line);
            fclose(f);
            return inst;
        }
        current++;
    }
    fclose(f);
    inst.opcode = OP_END;
    return inst;
}
