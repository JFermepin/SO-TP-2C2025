#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include <assert.h>
#include <commons/collections/list.h>
#include <commons/crypto.h>
#include <commons/log.h>
#include <errno.h>
#include <netdb.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// ---------- Módulos ----------
typedef enum {
    QUERY_CONTROL,
    WORKER,
    MASTER,
    STORAGE
} t_modulo;

// ---------- Códigos de operación ----------
typedef enum {
    // ----- USO GENERAL -----
    PAQUETE,
    HANDSHAKE,
    // ----- WORKER -> STORAGE -----
    CREATE_FILE,
    TRUNCATE_FILE,
    CREATE_TAG,
    COMMIT_TAG,
    DELETE_TAG,
    WRITE_BLOCK,
    READ_BLOCK,
    // ----- STORAGE -> WORKER -----
    OK,
    OPERACION_DESCONOCIDA,
    FILE_TAG_NOT_FOUND,
    FILE_TAG_ALREADY_EXISTS,
    NOT_ENOUGH_SPACE,
    WRITING_NOT_ALLOWED,
    OFF_LIMITS,
    ENVIO_BLOQUE,
    // ----- WORKER -> MASTER -----
    LECTURA_REALIZADA,   // Worker envía resultado de lectura
    QUERY_FINALIZADA_OK, // Worker finalizó query exitosamente
    QUERY_DESALOJADA,
    QUERY_ERROR_STORAGE,
    // ----- MASTER -> WORKER -----
    ENVIAR_QUERY, // Master asigna query al worker
    DESALOJAR_QUERY,
    // ----- MASTER -> QUERY_CONTROL -----
    // LECTURA_REALIZADA,  // Master envía resultado de lectura a Query Control
    QUERY_COMPLETADA,   // Query finalizó correctamente
    WORKER_DESCONECTADO // Query finalizA con error porque el Worker se deconecto
} t_opcode;

// ---------- Estructuras de datos ----------
typedef struct {
    uint32_t size;
    uint32_t offset;
    void *stream;
} t_buffer;

typedef struct {
    t_opcode opcode;
    t_buffer *buffer;
} t_paquete;

// ---------- API Paquetes ----------
t_paquete *crear_paquete(t_opcode opcode);
int enviar_paquete(t_paquete *paquete, int socket);
t_paquete *recibir_paquete(int socket);
void destruir_paquete(t_paquete *paquete);

// ---------- Serializacion dinamica ----------
int cargar_string_al_buffer(t_buffer *buffer, const char *string);
char *extraer_string_de_buffer(t_buffer *buffer);
int cargar_int_al_buffer(t_buffer *buffer, int value);
int extraer_int_de_buffer(t_buffer *buffer, int *out_value);
int cargar_bytes_al_buffer(t_buffer *buffer, const void *src, uint32_t size);
void *extraer_bytes_del_buffer(t_buffer *buffer, uint32_t *out_size);

void enviar_codigo_operacion(int socket, t_opcode codigo);
void enviar_buffer(int socket, void *data, int size);

#endif