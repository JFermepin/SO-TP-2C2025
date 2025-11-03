#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include <assert.h>
#include <commons/collections/list.h>
#include <commons/crypto.h>
#include <commons/log.h>
#include <netdb.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// Modulos
typedef enum {
    QUERY_CONTROL,
    WORKER,
    MASTER,
    STORAGE
} t_modulo;

// Enum de operaciones
typedef enum {
    // USO GENERAL
    PAQUETE,
    HANDSHAKE,
    // STORAGE
    // HANDSHAKE_BLOCKSIZE,
    // BLOCKSIZE_RESPONSE,
    CREATE_FILE,
    TRUNCATE_FILE,
    CREATE_TAG,
    COMMIT_TAG,
    DELETE_TAG,
    WRITE_BLOCK,
    READ_BLOCK,
    // TODO OPERACION SUCCESS
    OK,
    // ERRORES STORAGE
    FILE_TAG_NOT_FOUND,
    FILE_TAG_ALREADY_EXISTS,
    NOT_ENOUGH_SPACE,
    WRITING_NOT_ALLOWED,
    READING_OFF_LIMITS,
    // WORKER -> MASTER
    LECTURA_REALIZADA,   // Worker envía resultado de lectura
    QUERY_FINALIZADA_OK, // Worker finalizó query exitosamente
    // TODO
    // QUERY_CONTROL
    LECTURA,
    FIN_QUERY,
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

// Estructuras
typedef struct {
    uint32_t size;
    uint32_t offset;
    void *stream;
} t_buffer;

typedef struct {
    op_code codigo_operacion;
    t_buffer *buffer;
} t_paquete;

// Funciones
t_paquete *crear_paquete(op_code);
void agregar_a_paquete(t_paquete *, void *, uint32_t);
void enviar_paquete(t_paquete *, int);
void *serializar_paquete(t_paquete *, int *);
t_buffer *recibir_buffer_completo(int);
t_paquete *recibir_paquete(int);
void destruir_paquete(t_paquete *);
void cargar_string_al_buffer(t_buffer *, char *);
char *extraer_string_de_buffer(t_buffer *);
int extraer_int_de_buffer(t_buffer *);
void enviar_codigo_operacion(int socket, op_code codigo);
void enviar_buffer(int socket, void *data, int size);

void enviar_codigo_operacion(int socket, t_opcode codigo);
void enviar_buffer(int socket, void *data, int size);

#endif