#include "../include/query_interpreter/query_local.h"
#include <stdlib.h>
#include <string.h>

t_query_local *query_local_crear(uint32_t id, uint32_t pc, const char *path) {
    t_query_local *q = malloc(sizeof(t_query_local));
    q->id = id;
    q->pc = pc;
    q->activa = true;
    q->desalojada = false;
    if(path)
        strncpy(q->path_archivo, path, sizeof(q->path_archivo) - 1);
    q->path_archivo[sizeof(q->path_archivo) - 1] = '\0';
    return q;
}

void query_local_destruir(t_query_local *q) {
    if(!q)
        return;
    free(q);
}
