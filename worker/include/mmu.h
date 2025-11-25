#ifndef MMU_H
#define MMU_H

#include "types.h"

void mmu_init(int tam_memoria, int tam_pagina, int retardo, const char* algoritmo);
void mmu_read(const char* file, const char* tag, int direccion_base, int tamanio, char* buffer);
void mmu_write(const char* file, const char* tag, int direccion_base, const char* contenido);
void mmu_flush(const char* file, const char* tag);
void mmu_flush_all();
void mmu_destroy();

#endif
