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

int inicializar_conexiones_worker() {

    if(conectarse_a_storage() == -1) {
        return -1;
    }
    if(conectarse_a_master() == -1) {
        return -1;
    }

    return 0;
}

int conectarse_a_storage() {

    log_debug(logger_worker, "Conectandose a Storage...");

    // Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_STORAGE, PUERTO_STORAGE, logger_worker);
    if(fd_servidor == -1) {
        log_error(logger_worker, "No se pudo conectar con el Storage %s:%s.", IP_STORAGE, PUERTO_STORAGE);
        return -1;
    }

    log_debug(logger_worker, "Conexión a Storage exitosa. IP: %s, Puerto: %s.", IP_STORAGE, PUERTO_STORAGE);

    // Enviar Handshake a Storage (ID)
    if(handshake(fd_servidor) == -1) {
        log_error(logger_worker, "Error al realizar handshake con Storage.");
        close(fd_servidor);
        return -1;
    }

    log_debug(logger_worker, "ID enviado a Storage");

    // Reservar memoria para pasar el socket al hilo
    socket_storage = fd_servidor;

    if(pthread_create(&tid_storage, NULL, atender_conexion_storage, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Storage.");
        close(fd_servidor);
        socket_storage = -1;
        return -1;
    }

    log_debug(logger_worker, "Hilo para el Storage creado.");
    
    pthread_detach(tid_storage);
    
    return 0;
}

int conectarse_a_master() {

    log_debug(logger_worker, "Conectandose a Master...");

    // Conectar como cliente a Master
    int fd_servidor = crear_conexion(IP_MASTER, PUERTO_MASTER, logger_worker);
    if(fd_servidor == -1) {
        log_error(logger_worker, "No se pudo conectar con el Master %s:%s.", IP_MASTER, PUERTO_MASTER);
        return -1;
    }

    // Enviar Handshake a Master (ID)
    if(handshake(fd_servidor) == -1) {
        log_error(logger_worker, "Error al realizar handshake con Master.");
        close(fd_servidor);
        return -1;
    }

    log_debug(logger_worker, "ID enviado a Master");

    socket_master = fd_servidor;
    if(pthread_create(&tid_master, NULL, atender_conexion_master, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Master.");
        close(fd_servidor);
        socket_master = -1;
        return -1;
    }
    
    log_debug(logger_worker, "Hilo para el Master creado.");

    pthread_join(tid_master, NULL);

    return 0;
}

void *atender_conexion_storage() {

    // Bucle principal para atender peticiones del Storage
    while(1) {
        t_paquete *paquete = recibir_paquete(socket_storage);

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

    close(socket_storage);
    socket_storage = -1;
    log_info(logger_worker, "Conexión cerrada con Storage");
    return NULL;
}

void *atender_conexion_master() {

    // Bucle principal para atender peticiones del Master
    while(1) {
        t_paquete *paquete = recibir_paquete(socket_master);

        if(paquete == NULL) {
            log_error(logger_worker, "Error al recibir paquete de Master o cliente desconectado");
            break;
        }

        switch(paquete->opcode) {
        case ENVIAR_QUERY:
            log_debug(logger_worker, "Opcode ENVIAR_QUERY recibido.");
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

    close(socket_master);
    socket_master = -1;
    log_info(logger_worker, "Conexión cerrada con Master");
    return NULL;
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

int handshake(int fd_servidor) {
    t_modulo modulo = WORKER;
    t_paquete *handshake_data = crear_paquete(HANDSHAKE);
    if(handshake_data == NULL) {
        log_error(logger_worker, "Error al crear paquete de handshake.");
        return -1;
    }

    if(cargar_int_al_buffer(handshake_data->buffer, (int)modulo) == -1) {
        log_error(logger_worker, "Error al cargar modulo en el buffer.");
        destruir_paquete(handshake_data);
        return -1;
    }

    if(cargar_int_al_buffer(handshake_data->buffer, WORKER_ID) == -1) {
        log_error(logger_worker, "Error al cargar WORKER_ID en el buffer.");
        destruir_paquete(handshake_data);
        return -1;
    }

    if(enviar_paquete(handshake_data, fd_servidor) == -1) {
        log_error(logger_worker, "Error al enviar paquete de handshake.");
        destruir_paquete(handshake_data);
        return -1;
    }

    destruir_paquete(handshake_data);
    return 0;
}

static int esperar_respuesta_storage() {
    t_paquete *respuesta = recibir_paquete(socket_storage);

    if(respuesta == NULL) {
        log_error(logger_worker, "Error: Desconexión o fallo al recibir respuesta de Storage.");
        return -1;
    }

    int resultado = 0;
    if(respuesta->opcode != OK) {
        log_warning(logger_worker, "Storage respondió con error (Opcode: %d)", respuesta->opcode);
        resultado = -1;
    } else {
        log_debug(logger_worker, "Storage respondió OK.");
    }

    destruir_paquete(respuesta);
    return resultado;
}

void storage_create(const char *file, const char *tag) {
    t_paquete *paquete = crear_paquete(CREATE_FILE);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    esperar_respuesta_storage();
}

void storage_truncate(const char *file, const char *tag, int size) {
    t_paquete *paquete = crear_paquete(TRUNCATE_FILE);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, size);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    esperar_respuesta_storage();
}

void storage_tag(const char *file, const char *tag, const char *new_file, const char *new_tag) {
    t_paquete *paquete = crear_paquete(CREATE_TAG);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_string_al_buffer(paquete->buffer, (char *)new_file);
    cargar_string_al_buffer(paquete->buffer, (char *)new_tag);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    esperar_respuesta_storage();
}

void storage_commit(const char *file, const char *tag) {
    t_paquete *paquete = crear_paquete(COMMIT_TAG);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    esperar_respuesta_storage();
}

void storage_delete(const char *file, const char *tag) {
    t_paquete *paquete = crear_paquete(DELETE_TAG);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    esperar_respuesta_storage();
}

int storage_read_block(const char *file, const char *tag, int page_number, void *dest_buffer, int block_size) {
    t_paquete *paquete = crear_paquete(READ_BLOCK);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, page_number);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(socket_storage);
    if(!respuesta)
        return -1;

    if(respuesta->opcode != OK && respuesta->opcode != LECTURA_REALIZADA) {
        log_error(logger_worker, "Error leyendo bloque. Storage Code: %d", respuesta->opcode);
        destruir_paquete(respuesta);
        return -1;
    }

    if(respuesta->buffer->size > 0 && respuesta->buffer->stream != NULL) {
        memcpy(dest_buffer, respuesta->buffer->stream, block_size);
    } else {
        memset(dest_buffer, 0, block_size);
    }

    destruir_paquete(respuesta);
    return 0;
}

int storage_write_block(const char *file, const char *tag, int page_number, const void *src_buffer, int block_size) {
    t_paquete *paquete = crear_paquete(WRITE_BLOCK);

    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, page_number);

    cargar_string_al_buffer(paquete->buffer, (char *)src_buffer);

    enviar_paquete(paquete, socket_storage);
    destruir_paquete(paquete);

    return esperar_respuesta_storage();
}

void master_send_read(uint32_t query_id, const char *contenido) {
    t_paquete *paquete = crear_paquete(LECTURA_REALIZADA);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)contenido);

    enviar_paquete(paquete, socket_master);
    destruir_paquete(paquete);
}

void master_notify_end(uint32_t query_id) {
    t_paquete *paquete = crear_paquete(QUERY_FINALIZADA_OK);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);

    enviar_paquete(paquete, socket_master);
    destruir_paquete(paquete);
}