#include "../include/mmu.h"

// extern int storage_read_block(const char* file, const char* tag, int page_number, void* dest_buffer, int block_size);
// extern int storage_write_block(const char* file, const char* tag, int page_number, const void* src_buffer, int block_size);

static void *memoria_interna = NULL;
static int tam_memoria = 0;
static int tam_pagina = 0;
static int cantidad_marcos = 0;
static int retardo_memoria = 0;
static char algoritmo[32] = {0};
static int puntero_clock = 0;

static Marco *tabla_marcos = NULL;
static pthread_mutex_t mutex_mmu;

static void delay_memoria() {
    if(retardo_memoria > 0) {
        usleep(retardo_memoria * 1000); // milisegundos -> microsegundos
    }
}

static int buscar_marco_libre() {
    for(int i = 0; i < cantidad_marcos; i++) {
        if(tabla_marcos[i].libre)
            return i;
    }
    return -1;
}

static int buscar_marco_por_pagina(const char *file, const char *tag, int pagina) {
    for(int i = 0; i < cantidad_marcos; i++) {
        if(!tabla_marcos[i].libre &&
           tabla_marcos[i].numero_pagina == pagina &&
           strcmp(tabla_marcos[i].file, file) == 0 &&
           strcmp(tabla_marcos[i].tag, tag) == 0) {
            log_trace(logger_worker, "Query %d: - Memoria HIT - File: %s - Tag: %s - Pagina: %d\n", query_actual->id, file, tag, pagina);
            return i;
        }
    }
    return -1;
}

static int elegir_victima_LRU() {
    int victima = -1;
    int64_t oldest = -1;
    for(int i = 0; i < cantidad_marcos; i++) {
        if(!tabla_marcos[i].libre) {
            if(temporal_gettime(tabla_marcos[i].ultima_ref) > oldest) {
                oldest = temporal_gettime(tabla_marcos[i].ultima_ref);
                victima = i;
            }
        }
    }
    if(victima == -1 || oldest == -1) {
        log_error(logger_worker, "MMU: Error al elegir víctima LRU");
        abort();
    }

    return victima;
}

static int avanzar_clock() {
    int actual = puntero_clock;
    puntero_clock = (puntero_clock + 1) % cantidad_marcos;
    return actual;
}

static int elegir_victima_CLOCKM() {
    // Algoritmo Clock Modificado (4 pasos conceptuales, reducidos a bucle)
    // Buscamos en orden de preferencia:
    // 1. (U=0, M=0) - Mejor víctima
    // 2. (U=0, M=1) - Segunda mejor (mientras bajamos U de 1 a 0)
    // Intentamos hasta encontrar víctima (garantizado eventualmente)
    while(true) {
        // Paso 1: Buscar (0, 0) sin modificar bit U
        int inicio = puntero_clock;
        do {
            Marco *m = &tabla_marcos[puntero_clock];
            if(!m->usado && !m->modificado) {
                int victima = puntero_clock;
                avanzar_clock(); // Dejar el puntero en el siguiente para la próxima
                return victima;
            }
            puntero_clock = (puntero_clock + 1) % cantidad_marcos;
        } while(puntero_clock != inicio);

        // Paso 2: Buscar (0, 1) cambiando U=1 -> U=0
        // Si encontramos (0, 1), esa es la víctima.
        // Si encontramos (1, X), lo cambiamos a (0, X) y seguimos.
        inicio = puntero_clock;
        do {
            Marco *m = &tabla_marcos[puntero_clock];
            if(!m->usado && m->modificado) {
                int victima = puntero_clock;
                avanzar_clock(); // Dejar el puntero en el siguiente
                return victima;
            }

            if(m->usado) {
                m->usado = false; // Segunda oportunidad
            }

            puntero_clock = (puntero_clock + 1) % cantidad_marcos;
        } while(puntero_clock != inicio);

        // Si llegamos acá, se ejecutaron los pasos 1 y 2 sin éxito.
        // Pero en el paso 2, habremos cambiado muchos U=1 a U=0.
        // Volvemos al inicio del while(true) para ejecutar pasos 3 y 4 (que son iguales a 1 y 2).
    }
    return 0;
}

t_opcode flush_victima_if_needed(int query_id, Marco *m, int marco_idx) {
    if(!m->modificado)
        return OK;

    void *origen = (char *)memoria_interna + (marco_idx * tam_pagina);

    t_opcode resultado = storage_write_block(query_id, m->file, m->tag, m->numero_pagina, origen, tam_pagina);

    if(resultado != OK) {
        log_trace(logger_worker, "## ERROR al flushear marco %d (File:%s Tag:%s Pag:%d)\n", marco_idx, m->file, m->tag, m->numero_pagina);
        return resultado;
    } else {
        log_trace(logger_worker, "## Query %d: - Bloque Lógico Escrito: %s:%s - Pag:%d (Marco %d)\n", query_id, m->file, m->tag, m->numero_pagina, marco_idx);
    }

    m->modificado = false;
    return OK;
}

t_opcode cargar_pagina_en_marco(int query_id, int marco_index, const char *file, const char *tag, int pagina) {

    void *destino = (char *)memoria_interna + (marco_index * tam_pagina);

    t_paquete *respuesta = storage_read_block(query_id, file, tag, pagina, tam_pagina);
    if(respuesta->opcode != OK) {
        log_warning(logger_worker, "MMU: WARNING storage_read_block falló para %s:%s pag %d (marco %d). Se carga 0s.", file, tag, pagina, marco_index);
        t_opcode codigo_error = respuesta->opcode;
        destruir_paquete(respuesta);
        return codigo_error;
    } else {
        uint32_t tam_buffer;
        void *data = extraer_bytes_del_buffer(respuesta->buffer, &tam_buffer);
        log_trace(logger_worker, "Query %d: Storage leyó %.*s", query_id, tam_buffer, (char *)data);
        memcpy(destino, data, tam_pagina);
        log_info(logger_worker, "Query %d: Memoria Add File: %s - Tag: %s - Pagina: %d - Marco: %d", query_id, file, tag, pagina, marco_index);
        free(data);
        destruir_paquete(respuesta);
    }

    Marco *m = &tabla_marcos[marco_index];
    strncpy(m->file, file, sizeof(m->file) - 1);
    m->file[sizeof(m->file) - 1] = '\0';
    strncpy(m->tag, tag, sizeof(m->tag) - 1);
    m->tag[sizeof(m->tag) - 1] = '\0';
    m->numero_pagina = pagina;
    m->modificado = false;
    m->usado = true;
    if(m->ultima_ref) {
        temporal_destroy(m->ultima_ref);
    }
    m->ultima_ref = temporal_create();
    m->libre = false;

    log_info(logger_worker, "## Query %d: Se asigna el Marco: %d a la Página: %d perteneciente al - File: %s - Tag: %s\n", query_id, marco_index, pagina, file, tag);

    return OK;
}

t_opcode mmu_traer_pagina(int query_id, const char *file, const char *tag, int pagina, int *marco) {

    *marco = buscar_marco_libre();
    if(*marco != -1) {
        return cargar_pagina_en_marco(query_id, *marco, file, tag, pagina);
    }

    int victima_index;
    if(strcmp(algoritmo, "CLOCK-M") == 0 || strcmp(algoritmo, "CLOCKM") == 0 || strcmp(algoritmo, "CLOCK") == 0) {
        victima_index = elegir_victima_CLOCKM();
    } else {
        victima_index = elegir_victima_LRU();
    }

    Marco *victima = &tabla_marcos[victima_index];

    log_info(logger_worker, "## Query %d: Se reemplaza la página %s:%s/%d por la %s:%s/%d", query_id, victima->file, victima->tag, victima->numero_pagina, file, tag, pagina);

    log_info(logger_worker, "Query %d: Se libera el Marco: %d perteneciente al File: %s Tag: %s", query_id, victima_index, victima->file, victima->tag);

    t_opcode resultado_flush = flush_victima_if_needed(query_id, victima, victima_index);
    if(resultado_flush != OK) {
        return resultado_flush;
    }

    *marco = victima_index;

    t_opcode resultado = cargar_pagina_en_marco(query_id, *marco, file, tag, pagina);
    if(resultado != OK) {
        return resultado;
    }

    return OK;
}

void mmu_init(int _tam_memoria, int _tam_pagina, int _retardo, const char *_algoritmo) {

    pthread_mutex_init(&mutex_mmu, NULL);

    tam_memoria = _tam_memoria;
    tam_pagina = _tam_pagina;
    retardo_memoria = _retardo;

    if(_algoritmo)
        strncpy(algoritmo, _algoritmo, sizeof(algoritmo) - 1);
    else
        algoritmo[0] = '\0';

    if(tam_pagina <= 0) {
        log_error(logger_worker, "MMU Init: tam_pagina inválido (%d)", tam_pagina);
        exit(EXIT_FAILURE);
    }
    cantidad_marcos = tam_memoria / tam_pagina;
    if(cantidad_marcos <= 0) {
        log_error(logger_worker, "MMU Init: tam_memoria (%d) es insuficiente para el tam_pagina (%d)", tam_memoria, tam_pagina);
        exit(EXIT_FAILURE);
    }

    memoria_interna = malloc((size_t)tam_memoria);
    if(!memoria_interna) {
        log_error(logger_worker, "MMU Init: Fallo crítico en malloc de memoria_interna");
        exit(EXIT_FAILURE);
    }

    tabla_marcos = (Marco *)calloc((size_t)cantidad_marcos, sizeof(Marco));
    if(!tabla_marcos) {
        log_error(logger_worker, "MMU Init: Fallo crítico en calloc de tabla_marcos");
        free(memoria_interna);
        exit(EXIT_FAILURE);
    }

    for(int i = 0; i < cantidad_marcos; i++) {
        tabla_marcos[i].libre = true;
        tabla_marcos[i].file[0] = '\0';
        tabla_marcos[i].tag[0] = '\0';
        tabla_marcos[i].numero_pagina = -1;
        tabla_marcos[i].modificado = false;
        tabla_marcos[i].usado = false;
        tabla_marcos[i].ultima_ref = NULL;
    }

    puntero_clock = 0;

    log_info(logger_worker, "[MMU] Inicializada: tam_memoria=%d, tam_pagina=%d, marcos=%d, algoritmo=%s, retardo=%dms", tam_memoria, tam_pagina, cantidad_marcos, algoritmo, retardo_memoria);
}

t_opcode mmu_read(int query_id, const char *file, const char *tag, int direccion_base, int tamanio, void *buffer, int *bytes) {

    pthread_mutex_lock(&mutex_mmu);

    if(!buffer || tamanio <= 0) {
        pthread_mutex_unlock(&mutex_mmu);
        return -1;
    }

    int bytes_leidos = 0;

    while(bytes_leidos < tamanio) {
        int addr = direccion_base + bytes_leidos;
        int pagina = addr / tam_pagina;
        int offset = addr % tam_pagina;
        int bytes_posibles = tam_pagina - offset;
        int bytes_a_leer = (tamanio - bytes_leidos < bytes_posibles) ? (tamanio - bytes_leidos) : bytes_posibles;

        int marco = buscar_marco_por_pagina(file, tag, pagina);
        if(marco == -1) {
            log_info(logger_worker, "Query %d: Memoria Miss File: %s - Tag: %s Pagina: %d", query_id, file, tag, pagina);
            t_opcode respuesta = mmu_traer_pagina(query_id, file, tag, pagina, &marco);
            if(respuesta != OK) {
                log_trace(logger_worker, "Query %d: - Error al traer página - File: %s - Tag: %s - Pagina: %d\n", query_id, file, tag, pagina);
                pthread_mutex_unlock(&mutex_mmu);
                return respuesta;
            }
        }

        delay_memoria();

        void *origen = (char *)memoria_interna + (marco * tam_pagina) + offset;
        memcpy(buffer + bytes_leidos, origen, (size_t)bytes_a_leer);

        tabla_marcos[marco].usado = true;
        if(tabla_marcos[marco].ultima_ref) {
            temporal_destroy(tabla_marcos[marco].ultima_ref);
        }
        tabla_marcos[marco].ultima_ref = temporal_create();
        log_info(logger_worker, "Query %d: Acción: LEER - Dirección Física: %d - Bytes: %d\n", query_id, addr, bytes_a_leer);

        bytes_leidos += bytes_a_leer;
    }

    *bytes = bytes_leidos;

    pthread_mutex_unlock(&mutex_mmu);

    return OK;
}

t_opcode mmu_write(int query_id, const char *file, const char *tag, int direccion_base, const char *contenido) {

    pthread_mutex_lock(&mutex_mmu);

    if(!contenido)
        abort();

    int len = (int)strlen(contenido);
    int bytes_escritos = 0;

    while(bytes_escritos < len) {
        int addr = direccion_base + bytes_escritos;
        int pagina = addr / tam_pagina;
        int offset = addr % tam_pagina;
        int bytes_posibles = tam_pagina - offset;
        int bytes_a_escribir = (len - bytes_escritos < bytes_posibles) ? (len - bytes_escritos) : bytes_posibles;

        int marco = buscar_marco_por_pagina(file, tag, pagina);
        if(marco == -1) {
            printf("Query %u: Acción: ESCRIBIR - Dirección Física: %d-%d - Marco:%d - Offset:%d - Bytes:%d\n", query_id, marco, pagina, marco, offset, bytes_a_escribir);
            t_opcode respuesta = mmu_traer_pagina(query_id, file, tag, pagina, &marco);
            if(respuesta != OK) {
                printf("Query %d: - Error al traer página para escribir - File: %s - Tag: %s - Pagina: %d\n", query_id, file, tag, pagina);
                pthread_mutex_unlock(&mutex_mmu);
                return respuesta;
            }
        }

        delay_memoria();

        void *destino = (char *)memoria_interna + (marco * tam_pagina) + offset;
        memcpy(destino, contenido + bytes_escritos, (size_t)bytes_a_escribir);

        tabla_marcos[marco].modificado = true;
        tabla_marcos[marco].usado = true;
        if(tabla_marcos[marco].ultima_ref) {
            temporal_destroy(tabla_marcos[marco].ultima_ref);
        }
        tabla_marcos[marco].ultima_ref = temporal_create();

        int max_print = TAM_PAGINA;
        int print_len = bytes_a_escribir < max_print ? bytes_a_escribir : max_print;
        log_info(logger_worker, "Query %d: Acción: ESCRIBIR - Dirección Física: %d - Valor: %.*s\n", query_id, addr, print_len, (const char *)(contenido + bytes_escritos));

        bytes_escritos += bytes_a_escribir;
    }

    pthread_mutex_unlock(&mutex_mmu);

    return OK;
}

t_opcode mmu_flush(int query_id, const char *file, const char *tag) {

    pthread_mutex_lock(&mutex_mmu);

    log_trace(logger_worker, "[MMU] Flush de File: %s Tag: %s", file, tag);
    for(int i = 0; i < cantidad_marcos; i++) {
        if(!tabla_marcos[i].libre &&
           strcmp(tabla_marcos[i].file, file) == 0 &&
           strcmp(tabla_marcos[i].tag, tag) == 0 &&
           tabla_marcos[i].modificado) {

            void *origen = (char *)memoria_interna + (i * tam_pagina);
            t_opcode respuesta = storage_write_block(query_id, file, tag, tabla_marcos[i].numero_pagina, origen, tam_pagina);
            if(respuesta == OK) {
                tabla_marcos[i].modificado = false;
                log_trace(logger_worker, "Query %d: - Bloque Lógico Escrito: %s:%s - Pag:%d (Marco %d)", query_id, file, tag, tabla_marcos[i].numero_pagina, i);
            } else {
                log_error(logger_worker, "MMU: ERROR al escribir bloque %s:%s pag %d (marco %d)", file, tag, tabla_marcos[i].numero_pagina, i);
                pthread_mutex_unlock(&mutex_mmu);
                return respuesta;
            }
        }
    }

    pthread_mutex_unlock(&mutex_mmu);

    return OK;
}

t_opcode mmu_flush_all(int query_id) {

    pthread_mutex_lock(&mutex_mmu);

    log_trace(logger_worker, "Flush global de todas las páginas modificadas");
    for(int i = 0; i < cantidad_marcos; i++) {
        if(!tabla_marcos[i].libre && tabla_marcos[i].modificado) {
            void *origen = (char *)memoria_interna + (i * tam_pagina);
            t_opcode respuesta = storage_write_block(query_id, tabla_marcos[i].file, tabla_marcos[i].tag, tabla_marcos[i].numero_pagina, origen, tam_pagina);
            if(respuesta == OK) {
                log_trace(logger_worker, "Query %d: - Bloque persistido %s:%s pag %d (marco %d)", query_id, tabla_marcos[i].file, tabla_marcos[i].tag, tabla_marcos[i].numero_pagina, i);
                tabla_marcos[i].modificado = false;
            } else {
                log_error(logger_worker, "ERROR persistiendo %s:%s pag %d (marco %d)", tabla_marcos[i].file, tabla_marcos[i].tag, tabla_marcos[i].numero_pagina, i);
                pthread_mutex_unlock(&mutex_mmu);
                return respuesta;
            }
        }
    }

    pthread_mutex_unlock(&mutex_mmu);

    return OK;
}