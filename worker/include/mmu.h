#ifndef MMU_H
#define MMU_H

#include "conexiones.h"
#include "gestor_worker.h"
#include "types.h"

void mmu_init(int _tam_memoria, int _tam_pagina, int _retardo, const char *_algoritmo);

t_opcode mmu_traer_pagina(int query_id, const char *file, const char *tag, int pagina, int *marco);
t_opcode cargar_pagina_en_marco(int query_id, int marco_index, const char *file, const char *tag, int pagina);

t_opcode mmu_read(int query_id, const char *file, const char *tag, int direccion_base, int tamanio, void *buffer, int *bytes);
t_opcode mmu_write(int query_id, const char *file, const char *tag, int direccion_base, const char *contenido);
t_opcode mmu_flush(int query_id, const char *file, const char *tag);
t_opcode mmu_flush_all(int query_id);
t_opcode flush_victima_if_needed(int query_id, Marco *m, int marco_idx);

#endif
