#ifndef QUERY_LOCAL_H
#define QUERY_LOCAL_H

#include <stdbool.h>
#include <stdint.h>
#include "../include/gestor_worker.h"

typedef struct {
    uint32_t id;
    uint32_t pc;
    char path_archivo[256];
    bool activa;
    bool desalojada;
} t_query_local;

t_query_local *query_local_crear(uint32_t id, uint32_t pc, const char *path);
void query_local_destruir(t_query_local *q);

#endif
