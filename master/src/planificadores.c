#include "../include/planificadores.h"

uint32_t contador_query = 0;

uint32_t generar_query_id() {
    return contador_query++;
}

