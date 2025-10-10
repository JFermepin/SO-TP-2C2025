#ifndef PROTOCOLO_H_
#define PROTOCOLO_H_

#include<stdio.h>
#include<stdint.h>
#include<stdlib.h>
#include<signal.h>
#include<sys/socket.h>
#include<unistd.h>
#include<netdb.h>
#include<commons/log.h>
#include<commons/collections/list.h>
#include<string.h>
#include<assert.h>

//Modulos
typedef enum {
    QUERY_CONTROL,
    WORKER,
    MASTER,
    STORAGE
} tipo_modulo;

//Enum de operaciones
typedef enum {
    //USO GENERAL
    PAQUETE,
    HANDSHAKE,
    //TODO
     //WORKER -> MASTER
    WORKER_LISTO,           // Worker está listo para recibir query
    LECTURA_REALIZADA,      // Worker envía resultado de lectura
    QUERY_FINALIZADA_OK,    // Worker finalizó query exitosamente
    QUERY_FINALIZADA_ERROR, // Worker finalizó query con error

     //MASTER -> WORKER
    ASIGNAR_QUERY,          // Master asigna query al worker
    
    //QUERY_CONTROL -> MASTER
    DESCONEXION_QUERY,

    //MASTER -> QUERY_CONTROL
    RESULTADO_LECTURA,      // Reenvío de lectura del worker
    QUERY_COMPLETADA,       // Query finalizó correctamente
    QUERY_ERROR             // Query finalizó con error
} op_code;

//Estructuras
typedef struct {
    uint32_t size;
    uint32_t offset;
    void* stream;
} t_buffer;

typedef struct {
    op_code codigo_operacion;
    t_buffer* buffer;
} t_paquete;

// Funciones
t_paquete* crear_paquete(op_code);
void agregar_a_paquete(t_paquete*, void*, uint32_t);
void enviar_paquete(t_paquete*, int);
void* serializar_paquete(t_paquete*, int*);
t_buffer* recibir_buffer_completo(int);
t_paquete* recibir_paquete(int);
void destruir_paquete(t_paquete*);
void cargar_string_al_buffer(t_buffer*, char*);
char* extraer_string_de_buffer(t_buffer*);
int extraer_int_de_buffer(t_buffer*);

#endif