#ifndef MMU_H
#define MMU_H

void mmu_init(int tam_memoria, int tam_pagina, int retardo, const char *algoritmo);

void mmu_read(int query_id, const char *file, const char *tag, int direccion_base, int tamanio, char *buffer);
void mmu_write(int query_id, const char *file, const char *tag, int direccion_base, const char *contenido);
void mmu_flush(int query_id, const char *file, const char *tag);
void mmu_flush_all(int query_id);
void mmu_destroy();

#endif
