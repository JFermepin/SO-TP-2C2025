#include "../include/conexiones.h"
#include "../include/query_interpreter/dispatcher.h"
#include "../include/query_interpreter/fetcher.h"
#include "../include/query_interpreter/query_local.h"
#include "../include/types.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void inicializar_conexiones_worker() {

    conectarse_a_storage();
    conectarse_a_master();
}

void conectarse_a_storage() {

    log_info(logger_worker, "Conectandose a Storage...");

    // Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_STORAGE, PUERTO_STORAGE, logger_worker);

    // Enviar Handshake a Storage (ID)
    handshake(fd_servidor);
    log_info(logger_worker, "ID enviado a Storage");

    // Reservar memoria para pasar el socket al hilo
    socket_storage = malloc(sizeof(int));
    *socket_storage = fd_servidor;

    pthread_t storage_tid;
    if(pthread_create(&storage_tid, NULL, atender_conexion_storage, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Storage.");
        free(socket_storage);
        exit(EXIT_FAILURE);
    }

    pthread_detach(storage_tid);
    log_info(logger_worker, "Hilo para el Storage creado.");
}

void conectarse_a_master() {

    log_info(logger_worker, "Conectandose a Master...");

    // Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_MASTER, PUERTO_MASTER, logger_worker);

    // Enviar Handshake a Master (ID)
    handshake(fd_servidor);
    log_info(logger_worker, "ID enviado a Master");

    // Reservar memoria para pasar el socket al hilo
    socket_master = malloc(sizeof(int));
    *socket_master = fd_servidor;

    pthread_t master_tid;
    if(pthread_create(&master_tid, NULL, atender_conexion_master, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Master.");
        free(socket_master);
        exit(EXIT_FAILURE);
    }

    pthread_join(master_tid, NULL);
    // TODO ver si aca se puede hacer detach tmb y mantener vivo al modulo desde otro lado
    log_info(logger_worker, "Hilo para el Master creado.");
}

void *atender_conexion_storage() {

    // Bucle principal para atender peticiones del Storage
    while(1) {
        t_paquete *paquete = recibir_paquete(*socket_storage);

        if(paquete == NULL) {
            log_error(logger_worker, "Error al recibir paquete de Storage o cliente desconectado");
            break;
        }

        switch(paquete->opcode) {
        // TODO
        default:
            log_info(logger_worker, "Operación recibida: %d", paquete->opcode);
            // log_warning(logger_worker, "Operación no reconocida: %d", paquete->opcode);
            break;
        }

        destruir_paquete(paquete);
    }

    close(*socket_storage);
    log_info(logger_worker, "Conexión cerrada con Storage");
    return NULL;
}

void *atender_conexion_master() {

    // Bucle principal para atender peticiones del Master
    while(1) {
        t_paquete *paquete = recibir_paquete(*socket_master);

        if(paquete == NULL) {
            log_error(logger_worker, "Error al recibir paquete de Master o cliente desconectado");
            break;
        }

        switch(paquete->opcode) {
        case ENVIAR_QUERY:
            manejar_enviar_query(paquete);
            break;

        case DESALOJAR_QUERY:
            manejar_desalojo_query();
            break;

        default:
            log_warning(logger_worker,
                        "[MASTER] Opcode no manejado: %d", paquete->opcode);
            break;
        }

        destruir_paquete(paquete);
    }

    close(*socket_master);
    log_info(logger_worker, "Conexión cerrada con Master");
    return NULL;
}

void handshake(int fd_servidor) {
    t_modulo modulo = WORKER;
    t_paquete *handshake_data = crear_paquete(HANDSHAKE); // TODO: chequear error

    cargar_int_al_buffer(handshake_data->buffer, (int)modulo); // TODO: chequear error
    cargar_int_al_buffer(handshake_data->buffer, WORKER_ID);   // TODO: chequear error

    enviar_paquete(handshake_data, fd_servidor); // TODO: chequear error
    destruir_paquete(handshake_data);
}

t_query_local *query_actual = NULL;

void manejar_enviar_query(t_paquete *paquete) {

    paquete->buffer->offset = 0;

    int qid;
    int qpc;

    if(extraer_int_de_buffer(paquete->buffer, &qid) != 0) {
        log_error(logger_worker, "[ENVIAR_QUERY] Error leyendo qid");
        return;
    }

    if(extraer_int_de_buffer(paquete->buffer, &qpc) != 0) {
        log_error(logger_worker, "[ENVIAR_QUERY] Error leyendo pc");
        return;
    }

    char *path = extraer_string_de_buffer(paquete->buffer);
    if(!path) {
        log_error(logger_worker, "[ENVIAR_QUERY] Error leyendo path");
        return;
    }

    log_info(logger_worker,
             "[MASTER -> WORKER] ENVIAR_QUERY: id=%d pc=%d path=%s",
             qid, qpc, path);

    if(query_actual != NULL) {
        query_local_destruir(query_actual);
        query_actual = NULL;
    }

    query_actual = query_local_crear(qid, qpc, path);

    free(path);

    run_query(query_actual);
}

void manejar_desalojo_query() {
    if(query_actual == NULL) {
        log_warning(logger_worker,
                    "[MASTER -> WORKER] DESALOJAR_QUERY recibido pero no hay query corriendo");
        return;
    }

    log_info(logger_worker,
             "[MASTER -> WORKER] Desalojando la Query %d...",
             query_actual->id);

    query_actual->desalojada = true;
}