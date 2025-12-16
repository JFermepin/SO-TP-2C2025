#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include "gestor_worker.h"
#include "query_interpreter/dispatcher.h"
#include "query_interpreter/fetcher.h"
#include "query_interpreter/query_local.h"
#include "types.h"

int conectarse_a_storage();
int conectarse_a_master();
void *atender_conexion_master();
int handshake(int);

void manejar_recepcion_query(t_paquete *paquete);
void manejar_desalojo_query(int query_id);

t_opcode storage_create(uint32_t query_id, const char *file, const char *tag);
t_opcode storage_truncate(uint32_t query_id, const char *file, const char *tag, int size);
t_opcode storage_tag(uint32_t query_id, const char *file, const char *tag, const char *new_file, const char *new_tag);
t_opcode storage_commit(uint32_t query_id, const char *file, const char *tag);
t_opcode storage_delete(uint32_t query_id, const char *file, const char *tag);

t_paquete *storage_read_block(uint32_t query_id, const char *file, const char *tag, int page_number, int block_size);
t_opcode storage_write_block(uint32_t query_id, const char *file, const char *tag, int page_number, const void *src_buffer, int block_size);

void master_send_read(uint32_t query_id, char *, char *, int, const void *contenido);
void master_notify_end(t_opcode origen, t_opcode razon, int query_id);

#endif