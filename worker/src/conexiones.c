#include "../include/conexiones.h"
#include "../include/query_interpreter/dispatcher.h"
#include "../include/query_interpreter/fetcher.h"
#include "../include/query_interpreter/query_local.h"
#include "../include/types.h"

int conectarse_a_storage() {

    log_trace(logger_worker, "Conectandose a Storage...");

    // Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_STORAGE, PUERTO_STORAGE, logger_worker);

    // Enviar Handshake a Storage (ID)
    handshake(fd_servidor);
    log_trace(logger_worker, "ID enviado a Storage");

    // Reservar memoria para pasar el socket al hilo
    socket_storage = malloc(sizeof(int));
    *socket_storage = fd_servidor;

    recibir_tamanio_pagina();

    // pthread_t storage_tid;
    // if(pthread_create(&storage_tid, NULL, atender_conexion_storage, NULL) != 0) {
    //     log_error(logger_worker, "Error creando el hilo para Storage.");
    //     free(socket_storage);
    //     return -1;
    // }

    // pthread_detach(storage_tid);
    // log_trace(logger_worker, "Hilo para el Storage creado.");

    return 0;
}

int conectarse_a_master() {

    log_trace(logger_worker, "Conectandose a Master...");

    // Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_MASTER, PUERTO_MASTER, logger_worker);

    // Enviar Handshake a Master (ID)
    handshake(fd_servidor);
    log_trace(logger_worker, "ID enviado a Master");

    // Reservar memoria para pasar el socket al hilo
    socket_master = malloc(sizeof(int));
    *socket_master = fd_servidor;

    pthread_t master_tid;
    if(pthread_create(&master_tid, NULL, atender_conexion_master, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Master.");
        free(socket_master);
        return -1;
    }

    pthread_join(master_tid, NULL);
    // TODO ver si aca se puede hacer detach tmb y mantener vivo al modulo desde otro lado
    log_trace(logger_worker, "Hilo para el Master creado.");

    return 0;
}

void *atender_conexion_storage() {

    // Bucle principal para atender respuestas del Storage
    while(1) {
        t_paquete *paquete = recibir_paquete(*socket_storage);

        if(paquete == NULL) {
            log_error(logger_worker, "Error al recibir paquete de Storage o cliente desconectado");
            break;
        }

        switch(paquete->opcode) {
        case HANDSHAKE:
            log_info(logger_worker, "Storage envió HANDSHAKE (TAM_PAGINA)");
            extraer_int_de_buffer(paquete->buffer, &TAM_PAGINA);
            log_info(logger_worker, "Tamaño de página recibido del Storage: %d bytes", TAM_PAGINA);
            break;

        case OK:
            log_debug(logger_worker, "Storage respondió OK.");
            break;

        case ENVIO_BLOQUE:
            // Es el bloque que llega cuando se pide al storage una pagina que no esta en memoria

            log_trace(logger_worker, "Se recibe ENVIO_BLOQUE");
            break;

        default:
            log_warning(logger_worker, "Storage respondió con error (Opcode: %d)", paquete->opcode);
            break;
        }

        destruir_paquete(paquete);
    }

    close(*socket_storage);
    log_trace(logger_worker, "Conexión cerrada con Storage");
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
            log_debug(logger_worker, "Opcode ENVIAR_QUERY recibido.");
            manejar_enviar_query(paquete);
            break;

        case DESALOJAR_QUERY:
            manejar_desalojo_query();
            break;

        default:
            log_warning(logger_worker, "[MASTER] Opcode no manejado: %d", paquete->opcode);
            break;
        }

        destruir_paquete(paquete);
    }

    close(*socket_master);
    log_trace(logger_worker, "Conexión cerrada con Master");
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

    log_info(logger_worker, "[MASTER -> WORKER] ENVIAR_QUERY: id=%d pc=%d path=%s", qid, qpc, path);

    if(query_actual != NULL) {
        query_local_destruir(query_actual);
        query_actual = NULL;
    }

    query_actual = query_local_crear(qid, qpc, path);

    free(path);

    run_query(query_actual);

    // Después de ejecutar la query, enviar respuesta al Master
    if(query_actual != NULL) {
        log_trace(logger_worker, "[WORKER -> MASTER] Query %d finalizada, enviando respuesta.", qid);

        // Crear y enviar paquete de query finalizada
        t_paquete *paquete_respuesta = crear_paquete(QUERY_FINALIZADA_OK);
        cargar_int_al_buffer(paquete_respuesta->buffer, query_actual->id);
        enviar_paquete(paquete_respuesta, *socket_master);
        destruir_paquete(paquete_respuesta);

        // Limpiar query
        query_local_destruir(query_actual);
        query_actual = NULL;
    }
}

void manejar_desalojo_query() {
    if(query_actual == NULL) {
        log_warning(logger_worker, "[MASTER -> WORKER] DESALOJAR_QUERY recibido pero no hay query corriendo");
        return;
    }

    log_info(logger_worker, "[MASTER -> WORKER] Desalojando la Query %d...", query_actual->id);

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

int recibir_tamanio_pagina() {

    t_paquete *paquete = recibir_paquete(*socket_storage);

    if(paquete == NULL) {
        log_error(logger_worker, "Error: Desconexión o fallo al recibir tamaño de pagina de Storage.");
        return -1;
    }

    switch(paquete->opcode) {
    case HANDSHAKE:
        extraer_int_de_buffer(paquete->buffer, &TAM_PAGINA);
        log_trace(logger_worker, "Tamaño de página recibido del Storage: %d bytes", TAM_PAGINA);
        break;

    default:
        log_warning(logger_worker, "Storage envió algo incorrecto: %d", paquete->opcode);
        destruir_paquete(paquete);
        return -1;
    }

    destruir_paquete(paquete);
    return 0;
}

void storage_create(uint32_t query_id, const char *file, const char *tag) {
    log_debug(logger_worker, "[Query %d] Enviando CREATE_FILE a Storage: %s:%s", query_id, file, tag);

    t_paquete *paquete = crear_paquete(CREATE_FILE);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    // esperar_respuesta_storage();
}

void storage_truncate(uint32_t query_id, const char *file, const char *tag, int size) {
    log_debug(logger_worker, "[Query %d] Enviando TRUNCATE_FILE a Storage: %s:%s size=%d", query_id, file, tag, size);

    t_paquete *paquete = crear_paquete(TRUNCATE_FILE);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, size);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    // esperar_respuesta_storage();
}

void storage_tag(uint32_t query_id, const char *file, const char *tag, const char *new_file, const char *new_tag) {
    log_debug(logger_worker, "[Query %d] Enviando CREATE_TAG a Storage: %s:%s -> %s:%s", query_id, file, tag, new_file, new_tag);

    t_paquete *paquete = crear_paquete(CREATE_TAG);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_string_al_buffer(paquete->buffer, (char *)new_file);
    cargar_string_al_buffer(paquete->buffer, (char *)new_tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    // esperar_respuesta_storage();
}

void storage_commit(uint32_t query_id, const char *file, const char *tag) {
    log_debug(logger_worker, "[Query %d] Enviando COMMIT_TAG a Storage: %s:%s", query_id, file, tag);

    t_paquete *paquete = crear_paquete(COMMIT_TAG);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    // esperar_respuesta_storage();
}

void storage_delete(uint32_t query_id, const char *file, const char *tag) {
    log_debug(logger_worker, "[Query %d] Enviando DELETE_TAG a Storage: %s:%s", query_id, file, tag);

    t_paquete *paquete = crear_paquete(DELETE_TAG);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    // esperar_respuesta_storage();
}

int storage_read_block(uint32_t query_id, const char *file, const char *tag, int page_number, void *dest_buffer, int block_size) {
    t_paquete *paquete = crear_paquete(READ_BLOCK);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, page_number);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    if(!respuesta)
        return -1;

    if(respuesta->opcode != OK && respuesta->opcode != ENVIO_BLOQUE) {
        log_error(logger_worker, "Error leyendo bloque. Storage Code: %d", respuesta->opcode);
        destruir_paquete(respuesta);
        return -1;
    }

    void *data = extraer_bytes_del_buffer(respuesta->buffer);

    // log_debug(logger_worker, "[Query %d] Bloque leído de Storage: %s:%s pag %d. Contenido: %s", query_id, file, tag, page_number, mem_hexstring(data, block_size));

    if(respuesta->buffer->size > 0 && respuesta->buffer->stream != NULL) {
        memcpy(dest_buffer, data, block_size);
    } else {
        memset(dest_buffer, '0', block_size);
    }

    destruir_paquete(respuesta);
    free(data);
    return 0;
}

int storage_write_block(uint32_t query_id, const char *file, const char *tag, int page_number, const void *src_buffer, int block_size) {
    t_paquete *paquete = crear_paquete(WRITE_BLOCK);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, page_number);

    // cargar_string_al_buffer(paquete->buffer, (char *)src_buffer);
    cargar_bytes_al_buffer(paquete->buffer, src_buffer, block_size);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    // t_opcode = esperar_respuesta_storage();

    return 0;
}

void master_send_read(uint32_t query_id, char *file, char *tag, int leidos, const void *contenido) {
    t_paquete *paquete = crear_paquete(LECTURA_REALIZADA);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, file);
    cargar_string_al_buffer(paquete->buffer, tag);
    cargar_bytes_al_buffer(paquete->buffer, contenido, leidos);

    enviar_paquete(paquete, *socket_master);
    destruir_paquete(paquete);
}

void master_notify_end(uint32_t query_id) {
    t_paquete *paquete = crear_paquete(QUERY_FINALIZADA_OK);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);

    enviar_paquete(paquete, *socket_master);
    destruir_paquete(paquete);
}