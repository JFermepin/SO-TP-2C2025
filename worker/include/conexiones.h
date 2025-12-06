#ifndef CONEXIONES_H_
#define CONEXIONES_H_

#include "gestor_worker.h"

int conectarse_a_storage();
int conectarse_a_master();
void *atender_conexion_storage();
void *atender_conexion_master();
int handshake(int);
int recibir_tamanio_pagina();

void manejar_enviar_query(t_paquete *paquete);
void manejar_desalojo_query(void);

void storage_create(uint32_t query_id, const char *file, const char *tag);
void storage_truncate(uint32_t query_id, const char *file, const char *tag, int size);
void storage_tag(uint32_t query_id, const char *file, const char *tag, const char *new_file, const char *new_tag);
void storage_commit(uint32_t query_id, const char *file, const char *tag);
void storage_delete(uint32_t query_id, const char *file, const char *tag);

int storage_read_block(uint32_t query_id, const char *file, const char *tag, int page_number, void *dest_buffer, int block_size);
int storage_write_block(uint32_t query_id, const char *file, const char *tag, int page_number, const void *src_buffer, int block_size);

void master_send_read(uint32_t query_id, char *, char *, int, const void *contenido);
void master_notify_end(uint32_t query_id);

#endif