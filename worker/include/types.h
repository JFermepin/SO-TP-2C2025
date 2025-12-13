#ifndef TYPES_H
#define TYPES_H

#include "gestor_worker.h"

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
    char raw_op[32];
    char file[64];
    char tag[64];

    // argumentos numéricos / direcciones
    char arg1[64]; // por ejemplo: direccion base / tamaño
    char arg2[64]; // tamaño / cantidad

    // contenido tipo string (para WRITE)
    char contenido[256];

    // Para la instrucción TAG (old → new)
    char new_file[64];
    char new_tag[64];
} Instruction;

OpCode decode_opcode(const char *op);

// mmu

typedef struct {
    int numero_pagina;
    int marco;
    bool modificada;
    bool presente;
    time_t ultima_ref; // lo uso mas adelante para lru
} PageEntry;

typedef struct {
    char file[64];
    char tag[32];
    PageEntry *paginas;
    int cantidad_paginas;
} PageTable;

// Estructura por marco (entrada de tabla de marcos)
typedef struct {
    bool libre;
    char file[64];
    char tag[32];
    int numero_pagina;
    bool modificado;        // dirty bit
    bool usado;             // bit usado para CLOCK-M
    t_temporal *ultima_ref; // timestamp para LRU
} Marco;

#endif
