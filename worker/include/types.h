#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include <time.h>

typedef enum {
    OP_CREATE,
    OP_TRUNCATE,
    OP_WRITE,
    OP_READ,
    OP_TAG,
    OP_COMMIT,
    OP_FLUSH,
    OP_DELETE,
    OP_END,
    OP_UNKNOWN
} OpCode;

typedef struct {
    OpCode opcode;
    char raw_op[32];//instruccion
    char arg1[64]; //generalmente tag
    char arg2[64]; //direccion base/tamaño
    char arg3[128]; //contenido para write y demas instrucciones
} Instruction;

OpCode decode_opcode(const char* op);


//mmu

typedef struct {
    int numero_pagina;
    int marco;
    bool modificada;
    bool presente;
    time_t ultima_ref;  //lo uso mas adelante para lru
} PageEntry;

typedef struct {
    char file[64];
    char tag[32];
    PageEntry* paginas;
    int cantidad_paginas;
} PageTable;

#endif
