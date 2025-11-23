#include "../include/mmu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void *memoria_interna = NULL;
static int tam_memoria = 0;
static int tam_pagina = 0;
static int cantidad_marcos = 0;
static int retardo_memoria = 0;
static char algoritmo[16];

typedef struct {
    bool libre;
    char filetag[128];
    int numero_pagina;
} Marco;

static Marco *tabla_marcos = NULL;

static void delay_memoria() {
    usleep(retardo_memoria * 1000);
}

static int buscar_marco_libre() {
    for(int i = 0; i < cantidad_marcos; i++) {
        if(tabla_marcos[i].libre)
            return i;
    }
    return -1;
}

void mmu_init(int _tam_memoria, int _tam_pagina, int _retardo, const char *_algoritmo) {
    tam_memoria = _tam_memoria;
    tam_pagina = _tam_pagina;
    retardo_memoria = _retardo;
    strncpy(algoritmo, _algoritmo, sizeof(algoritmo));

    cantidad_marcos = tam_memoria / tam_pagina;
    memoria_interna = malloc(tam_memoria);
    tabla_marcos = calloc(cantidad_marcos, sizeof(Marco));

    printf("[MMU] Inicializada con %d bytes, %d marcos de %d bytes. Algoritmo: %s\n",
           tam_memoria, cantidad_marcos, tam_pagina, algoritmo);
}

void mmu_read(const char *filetag, int direccion_base, int tamanio, char *buffer) {
    int pagina = direccion_base / tam_pagina;
    int offset = direccion_base % tam_pagina;

    delay_memoria();

    int marco = -1;
    for(int i = 0; i < cantidad_marcos; i++) {
        if(!tabla_marcos[i].libre && tabla_marcos[i].numero_pagina == pagina &&
           strcmp(tabla_marcos[i].filetag, filetag) == 0) {
            marco = i;
            break;
        }
    }

    if(marco == -1) {
        printf("[MMU] Memoria Miss - FileTag: %s - Página: %d\n", filetag, pagina);
        marco = buscar_marco_libre();
        if(marco == -1)
            marco = rand() % cantidad_marcos;
        tabla_marcos[marco].libre = false;
        strcpy(tabla_marcos[marco].filetag, filetag);
        tabla_marcos[marco].numero_pagina = pagina;
        printf("[MMU] Memoria Add - Página %d en Marco %d\n", pagina, marco);
        // TODO: solicitud al storage
    }

    void *direccion_fisica = memoria_interna + (marco * tam_pagina) + offset;
    memcpy(buffer, direccion_fisica, tamanio);
    buffer[tamanio] = '\0';
    printf("[MMU] READ FileTag: %s - Marco %d - Offset %d - Valor: %s\n", filetag, marco, offset, buffer);
}

void mmu_write(const char *filetag, int direccion_base, const char *contenido) {
    int pagina = direccion_base / tam_pagina;
    int offset = direccion_base % tam_pagina;

    delay_memoria();

    int marco = -1;
    for(int i = 0; i < cantidad_marcos; i++) {
        if(!tabla_marcos[i].libre && tabla_marcos[i].numero_pagina == pagina &&
           strcmp(tabla_marcos[i].filetag, filetag) == 0) {
            marco = i;
            break;
        }
    }

    if(marco == -1) {
        printf("[MMU] Memoria Miss (WRITE) - FileTag: %s - Página: %d\n", filetag, pagina);
        marco = buscar_marco_libre();
        if(marco == -1)
            marco = rand() % cantidad_marcos;
        tabla_marcos[marco].libre = false;
        strcpy(tabla_marcos[marco].filetag, filetag);
        tabla_marcos[marco].numero_pagina = pagina;
        printf("[MMU] Memoria Add - Página %d en Marco %d\n", pagina, marco);
    }

    void *direccion_fisica = memoria_interna + (marco * tam_pagina) + offset;
    memcpy(direccion_fisica, contenido, strlen(contenido));
    printf("[MMU] WRITE FileTag: %s - Marco %d - Offset %d - Valor: %s\n",
           filetag, marco, offset, contenido);
}

void mmu_flush(const char *filetag) {
    printf("[MMU] Flush de FileTag: %s\n", filetag);
    // TODO: logica del flush
}

void mmu_flush_all() {
    printf("[MMU] Flush global de todas las páginas modificadas\n");
}

void mmu_destroy() {
    free(memoria_interna);
    free(tabla_marcos);
    printf("[MMU] Memoria liberada\n");
}
