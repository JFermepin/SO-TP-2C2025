#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <limits.h>
#include <stdbool.h>

#include "mmu.h"

//extern int storage_read_block(const char* file, const char* tag, int page_number, void* dest_buffer, int block_size);
//extern int storage_write_block(const char* file, const char* tag, int page_number, const void* src_buffer, int block_size);

static void* memoria_interna = NULL;
static int tam_memoria = 0;
static int tam_pagina = 0;
static int cantidad_marcos = 0;
static int retardo_memoria = 0;
static char algoritmo[32] = {0};
static int puntero_clock = 0;
typedef struct {
    bool libre;
    char file[64];
    char tag[32];
    int numero_pagina;
    bool modificado;     
    bool usado;          
    time_t ultima_ref;   
} Marco;

static Marco* tabla_marcos = NULL;


static void delay_memoria() {
    if (retardo_memoria > 0) {
        usleep(retardo_memoria * 1000); 
    }
}

static int buscar_marco_libre() {
    for (int i = 0; i < cantidad_marcos; i++) {
        if (tabla_marcos[i].libre) return i;
    }
    return -1;
}

static int buscar_marco_por_pagina(const char* file, const char* tag, int pagina) {
    for (int i = 0; i < cantidad_marcos; i++) {
        if (!tabla_marcos[i].libre &&
            tabla_marcos[i].numero_pagina == pagina &&
            strcmp(tabla_marcos[i].file, file) == 0 &&
            strcmp(tabla_marcos[i].tag, tag) == 0) {
            return i;
        }
    }
    return -1;
}

static int elegir_victima_LRU() {
    int victima = -1;
    time_t oldest = LONG_MAX;
    for (int i = 0; i < cantidad_marcos; i++) {
        if (!tabla_marcos[i].libre) {
            if (tabla_marcos[i].ultima_ref <= 0) {
                victima = i;
                break;
            }
            if (tabla_marcos[i].ultima_ref < oldest) {
                oldest = tabla_marcos[i].ultima_ref;
                victima = i;
            }
        }
    }
    if (victima == -1) victima = 0;
    return victima;
}

static int avanzar_clock() {
    int actual = puntero_clock;
    puntero_clock = (puntero_clock + 1) % cantidad_marcos;
    return actual;
}

static int elegir_victima_CLOCKM() {
    for (;;) {
        Marco* m = &tabla_marcos[puntero_clock];
        if (!m->usado && !m->modificado) {
            return avanzar_clock();
        }
        if (m->usado) {
            m->usado = false;
            avanzar_clock();
            continue;
        }
        if (!m->usado && m->modificado) {
            return avanzar_clock();
        }
        avanzar_clock();
    }
    return 0;
}

static void flush_victima_if_needed(Marco* m) {
    if (!m->modificado) return;

    int idx = (int)(m - tabla_marcos);
    void* origen = (char*)memoria_interna + (idx * tam_pagina);

    int werr = storage_write_block(m->file, m->tag, m->numero_pagina, origen, tam_pagina);
    if (werr != 0) {
        printf("## MMU: ERROR al flushear marco %d (File:%s Tag:%s Pag:%d)\n",
               idx, m->file, m->tag, m->numero_pagina);
    } else {
        printf("## Query - Flush: Bloque persistido File:%s Tag:%s Pag:%d - Marco:%d\n",
               m->file, m->tag, m->numero_pagina, idx);
    }
    m->modificado = false;
}

static int cargar_pagina_en_marco(int marco_index, const char* file, const char* tag, int pagina) {
    void* destino = (char*)memoria_interna + (marco_index * tam_pagina);

    int rerr = storage_read_block(file, tag, pagina, destino, tam_pagina);
    if (rerr != 0) {
        memset(destino, 0, tam_pagina);
        printf("## MMU: WARNING storage_read_block falló para %s:%s pag %d (marco %d). Se carga 0s.\n",
               file, tag, pagina, marco_index);
    } else {
        printf("## Query - Memoria Add - File: %s - Tag: %s - Pagina: %d - Marco: %d\n",
               file, tag, pagina, marco_index);
    }

    Marco* m = &tabla_marcos[marco_index];
    strncpy(m->file, file, sizeof(m->file)-1); m->file[sizeof(m->file)-1] = '\0';
    strncpy(m->tag, tag, sizeof(m->tag)-1); m->tag[sizeof(m->tag)-1] = '\0';
    m->numero_pagina = pagina;
    m->modificado = false;
    m->usado = true;
    m->ultima_ref = time(NULL);
    m->libre = false;

    return marco_index;
}

static int mmu_traer_pagina(const char* file, const char* tag, int pagina) {
    int libre = buscar_marco_libre();
    if (libre != -1) {
        return cargar_pagina_en_marco(libre, file, tag, pagina);
    }

    int victima_index;
    if (strcmp(algoritmo, "CLOCK-M") == 0 || strcmp(algoritmo, "CLOCKM") == 0 || strcmp(algoritmo, "CLOCK") == 0) {
        victima_index = elegir_victima_CLOCKM();
    } else {
        victima_index = elegir_victima_LRU();
    }

    Marco* victima = &tabla_marcos[victima_index];

    printf("## Query: Se reemplaza la página %s:%s/%d por la nueva pag %d (Marco %d)\n",
           victima->file, victima->tag, victima->numero_pagina, pagina, victima_index);

    flush_victima_if_needed(victima);

    return cargar_pagina_en_marco(victima_index, file, tag, pagina);
}


void mmu_init(int _tam_memoria, int _tam_pagina, int _retardo, const char* _algoritmo) {
    tam_memoria = _tam_memoria;
    tam_pagina = _tam_pagina;
    retardo_memoria = _retardo;
    if (_algoritmo) strncpy(algoritmo, _algoritmo, sizeof(algoritmo)-1);
    else algoritmo[0] = '\0';

    if (tam_pagina <= 0) {
        fprintf(stderr, "mmu_init: tam_pagina inválido\n");
        exit(EXIT_FAILURE);
    }
    cantidad_marcos = tam_memoria / tam_pagina;
    if (cantidad_marcos <= 0) {
        fprintf(stderr, "mmu_init: tam_memoria demasiado pequeño para tam_pagina\n");
        exit(EXIT_FAILURE);
    }

    memoria_interna = malloc((size_t)tam_memoria);
    if (!memoria_interna) {
        perror("mmu_init: malloc memoria_interna");
        exit(EXIT_FAILURE);
    }

    tabla_marcos = (Marco*)calloc((size_t)cantidad_marcos, sizeof(Marco));
    if (!tabla_marcos) {
        perror("mmu_init: calloc tabla_marcos");
        free(memoria_interna);
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < cantidad_marcos; i++) {
        tabla_marcos[i].libre = true;
        tabla_marcos[i].file[0] = '\0';
        tabla_marcos[i].tag[0] = '\0';
        tabla_marcos[i].numero_pagina = -1;
        tabla_marcos[i].modificado = false;
        tabla_marcos[i].usado = false;
        tabla_marcos[i].ultima_ref = 0;
    }

    puntero_clock = 0;

    printf("[MMU] Inicializada: tam_memoria=%d, tam_pagina=%d, marcos=%d, algoritmo=%s, retardo=%dms\n",
           tam_memoria, tam_pagina, cantidad_marcos, algoritmo, retardo_memoria);
}

void mmu_read(const char* file, const char* tag, int direccion_base, int tamanio, char* buffer) {
    if (!buffer || tamanio <= 0) return;

    int bytes_leidos = 0;
    while (bytes_leidos < tamanio) {
        int addr = direccion_base + bytes_leidos;
        int pagina = addr / tam_pagina;
        int offset = addr % tam_pagina;
        int bytes_posibles = tam_pagina - offset;
        int bytes_a_leer = (tamanio - bytes_leidos < bytes_posibles) ? (tamanio - bytes_leidos) : bytes_posibles;

        int marco = buscar_marco_por_pagina(file, tag, pagina);
        if (marco == -1) {
            printf("Query: - Memoria Miss - File: %s - Tag: %s - Pagina: %d\n", file, tag, pagina);
            marco = mmu_traer_pagina(file, tag, pagina);
        }

        delay_memoria();

        void* origen = (char*)memoria_interna + (marco * tam_pagina) + offset;
        memcpy(buffer + bytes_leidos, origen, (size_t)bytes_a_leer);

        tabla_marcos[marco].usado = true;
        tabla_marcos[marco].ultima_ref = time(NULL);

        printf("Query: Acción: LEER - Dirección Física: %d-%d - Marco:%d - Offset:%d - Bytes:%d\n",
               marco, pagina, marco, offset, bytes_a_leer);

        bytes_leidos += bytes_a_leer;
    }

}

void mmu_write(const char* file, const char* tag, int direccion_base, const char* contenido) {
    if (!contenido) return;
    int len = (int)strlen(contenido);
    int bytes_escritos = 0;

    while (bytes_escritos < len) {
        int addr = direccion_base + bytes_escritos;
        int pagina = addr / tam_pagina;
        int offset = addr % tam_pagina;
        int bytes_posibles = tam_pagina - offset;
        int bytes_a_escribir = (len - bytes_escritos < bytes_posibles) ? (len - bytes_escritos) : bytes_posibles;

        int marco = buscar_marco_por_pagina(file, tag, pagina);
        if (marco == -1) {
            printf("Query: - Memoria Miss (WRITE) - File: %s - Tag: %s - Pagina: %d\n", file, tag, pagina);
            marco = mmu_traer_pagina(file, tag, pagina);
        }

        delay_memoria();

        void* destino = (char*)memoria_interna + (marco * tam_pagina) + offset;
        memcpy(destino, contenido + bytes_escritos, (size_t)bytes_a_escribir);

        tabla_marcos[marco].modificado = true;
        tabla_marcos[marco].usado = true;
        tabla_marcos[marco].ultima_ref = time(NULL);

        printf("Query: Acción: ESCRIBIR - Dirección Física: %d-%d - Marco:%d - Offset:%d - Bytes:%d\n",
               marco, pagina, marco, offset, bytes_a_escribir);

        bytes_escritos += bytes_a_escribir;
    }
}

void mmu_flush(const char* file, const char* tag) {
    printf("[MMU] Flush de File: %s Tag: %s\n", file, tag);
    for (int i = 0; i < cantidad_marcos; i++) {
        if (!tabla_marcos[i].libre &&
            strcmp(tabla_marcos[i].file, file) == 0 &&
            strcmp(tabla_marcos[i].tag, tag) == 0 &&
            tabla_marcos[i].modificado) {

            void* origen = (char*)memoria_interna + (i * tam_pagina);
            int werr = storage_write_block(file, tag, tabla_marcos[i].numero_pagina, origen, tam_pagina);
            if (werr == 0) {
                tabla_marcos[i].modificado = false;
                printf("## Query - Bloque Lógico Escrito: %s:%s - Pag:%d (Marco %d)\n",
                       file, tag, tabla_marcos[i].numero_pagina, i);
            } else {
                printf("## MMU: ERROR al escribir bloque %s:%s pag %d (marco %d)\n",
                       file, tag, tabla_marcos[i].numero_pagina, i);
            }
        }
    }
}

void mmu_flush_all() {
    printf("[MMU] Flush global de todas las páginas modificadas\n");
    for (int i = 0; i < cantidad_marcos; i++) {
        if (!tabla_marcos[i].libre && tabla_marcos[i].modificado) {
            void* origen = (char*)memoria_interna + (i * tam_pagina);
            int werr = storage_write_block(tabla_marcos[i].file, tabla_marcos[i].tag, tabla_marcos[i].numero_pagina, origen, tam_pagina);
            if (werr == 0) {
                printf("## MMU: Bloque persistido %s:%s pag %d (marco %d)\n",
                       tabla_marcos[i].file, tabla_marcos[i].tag, tabla_marcos[i].numero_pagina, i);
                tabla_marcos[i].modificado = false;
            } else {
                printf("## MMU: ERROR persistiendo %s:%s pag %d (marco %d)\n",
                       tabla_marcos[i].file, tabla_marcos[i].tag, tabla_marcos[i].numero_pagina, i);
            }
        }
    }
}

void mmu_destroy() {
    if (memoria_interna) free(memoria_interna);
    if (tabla_marcos) free(tabla_marcos);
    memoria_interna = NULL;
    tabla_marcos = NULL;
    printf("[MMU] Memoria liberada\n");
}