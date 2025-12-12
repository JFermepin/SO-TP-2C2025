#include "../include/query_interpreter/query_local.h"

t_query_local *query_local_crear(uint32_t id, uint32_t pc, const char *archivo_query) {
    t_query_local *q = malloc(sizeof(t_query_local));
    q->id = id;
    q->pc = pc;
    q->activa = true;
    q->desalojada = false;
    q->finalizada = false;
    q->path_archivo = string_from_format("%s/%s", PATH_QUERIES, archivo_query);

    return q;
}

void query_local_destruir(t_query_local *q) {
    if(!q)
        return;
    free(q->path_archivo);
    free(q);
}
