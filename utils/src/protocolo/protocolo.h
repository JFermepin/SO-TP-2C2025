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
    // USO GENERAL
    PAQUETE,
    HANDSHAKE,
    // STORAGE
    HANDSHAKE_BLOCKSIZE,
    OP_BLOCKSIZE_RESPONSE,
    OP_CREATE_FILE,
    OP_TRUNCATE_FILE,
    OP_CREATE_TAG,
    OP_COMMIT_TAG,
    OP_DELETE_TAG,
    OP_WRITE_BLOCK,
    OP_READ_BLOCK,
    OP_OK,
    OP_ERROR,
    // TODO
    // Estructuras
    // TODO
    // WORKER -> MASTER
    LECTURA_REALIZADA,   // Worker envía resultado de lectura
    QUERY_FINALIZADA_OK, // Worker finalizó query exitosamente
    // TODO
    // QUERY_CONTROL
    LECTURA,
    FIN_QUERY,
    // WORKER -> MASTER
    LECTURA_REALIZADA,   // Worker envía resultado de lectura
    QUERY_FINALIZADA_OK, // Worker finalizó query exitosamente
    QUERY_DESALOJADA,
    // MASTER -> WORKER
    ENVIAR_QUERY, // Master asigna query al worker
    DESALOJAR_QUERY,
    // QUERY_CONTROL -> MASTER
    // MASTER -> QUERY_CONTROL
    RESULTADO_LECTURA, // Reenvío de lectura del worker
    QUERY_COMPLETADA,  // Query finalizó correctamente
    QUERY_ERROR        // Query finalizó con error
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

void enviar_codigo_operacion(int socket, t_opcode codigo);
void enviar_buffer(int socket, void *data, int size);

#endif