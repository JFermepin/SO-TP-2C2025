#include "../include/conexiones.h"
#include "../include/worker.h"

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

    t_paquete *respuesta = recibir_paquete(*socket_storage);

    if(respuesta->opcode != HANDSHAKE) {
        log_error(logger_worker, "Error en handshake con Storage. Opcode recibido: %d", respuesta->opcode);
        destruir_paquete(respuesta);
        free(socket_storage);
        return -1;
    }

    extraer_int_de_buffer(respuesta->buffer, &TAM_PAGINA); // Leer el tamaño de página
    destruir_paquete(respuesta);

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
    log_trace(logger_worker, "Hilo para el Master creado.");

    return 0;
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
            manejar_recepcion_query(paquete);
            break;

        case DESALOJAR_QUERY:
            log_trace(logger_worker, "Opcode DESALOJAR_QUERY recibido.");
            paquete->buffer->offset = 0;
            int query_id;
            extraer_int_de_buffer(paquete->buffer, &query_id);
            log_trace(logger_worker, "Query ID extraído: %d", query_id);
            manejar_desalojo_query(query_id);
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

void manejar_recepcion_query(t_paquete *paquete) {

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

    char *archivo_query = extraer_string_de_buffer(paquete->buffer);
    if(!archivo_query) {
        log_error(logger_worker, "[ENVIAR_QUERY] Error leyendo el nombre del archivo de la query");
        return;
    }

    t_query_local *nueva_query = query_local_crear(qid, qpc, archivo_query);
    
    pthread_mutex_lock(&mutex_query_actual);
    
    if(query_actual != NULL) {
        log_error(logger_worker, "ENVIAR_QUERY recibido pero ya hay una query corriendo (ID: %d)", query_actual->id);
        pthread_mutex_unlock(&mutex_query_actual); // Liberar antes de salir
        query_local_destruir(nueva_query); // Limpiar la que creamos al pedo
        abort();
    }

    query_actual = nueva_query;

    pthread_mutex_unlock(&mutex_query_actual);

    free(archivo_query);

    log_info(logger_worker, "## Query %d: Se recibe la Query. El path de operaciones es: %s", qid, query_actual->path_archivo);

    pthread_t query_tid;
    if(pthread_create(&query_tid, NULL, run_query, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para la query recibida.");
        abort();
    }

    pthread_detach(query_tid);
    log_trace(logger_worker, "Hilo para la query creado.");
}

void manejar_desalojo_query(int query_id) {
    pthread_mutex_lock(&mutex_query_actual);
    if(query_actual == NULL) {
        log_error(logger_worker, "[MASTER -> WORKER] DESALOJAR_QUERY recibido pero no hay query corriendo");
        pthread_mutex_unlock(&mutex_query_actual);
        return;
    }

    if(query_id != query_actual->id) {
        log_error(logger_worker, "[MASTER -> WORKER] DESALOJAR_QUERY recibido para la query %d pero la query actual es %d", query_id, query_actual->id);
        pthread_mutex_unlock(&mutex_query_actual);
        abort();
    }

    query_actual->desalojada = true;
    pthread_mutex_unlock(&mutex_query_actual);
    log_trace(logger_worker, "Desalojo de query recibido correctamente");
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

t_opcode storage_create(uint32_t query_id, const char *file, const char *tag) {
    log_debug(logger_worker, "[Query %d] Enviando CREATE_FILE a Storage: %s:%s", query_id, file, tag);

    t_paquete *paquete = crear_paquete(CREATE_FILE);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    t_opcode resultado = respuesta->opcode;
    destruir_paquete(respuesta);

    return resultado;
}

t_opcode storage_truncate(uint32_t query_id, const char *file, const char *tag, int size) {
    log_debug(logger_worker, "[Query %d] Enviando TRUNCATE_FILE a Storage: %s:%s size=%d", query_id, file, tag, size);

    t_paquete *paquete = crear_paquete(TRUNCATE_FILE);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, size);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    t_opcode resultado = respuesta->opcode;
    destruir_paquete(respuesta);

    return resultado;
}

t_opcode storage_tag(uint32_t query_id, const char *file, const char *tag, const char *new_file, const char *new_tag) {
    log_debug(logger_worker, "[Query %d] Enviando CREATE_TAG a Storage: %s:%s -> %s:%s", query_id, file, tag, new_file, new_tag);

    t_paquete *paquete = crear_paquete(CREATE_TAG);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_string_al_buffer(paquete->buffer, (char *)new_file);
    cargar_string_al_buffer(paquete->buffer, (char *)new_tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    t_opcode resultado = respuesta->opcode;
    destruir_paquete(respuesta);

    return resultado;
}

t_opcode storage_commit(uint32_t query_id, const char *file, const char *tag) {
    log_debug(logger_worker, "[Query %d] Enviando COMMIT_TAG a Storage: %s:%s", query_id, file, tag);

    t_paquete *paquete = crear_paquete(COMMIT_TAG);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    t_opcode resultado = respuesta->opcode;
    destruir_paquete(respuesta);

    return resultado;
}

t_opcode storage_delete(uint32_t query_id, const char *file, const char *tag) {
    log_debug(logger_worker, "[Query %d] Enviando DELETE_TAG a Storage: %s:%s", query_id, file, tag);

    t_paquete *paquete = crear_paquete(DELETE_TAG);
    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    t_opcode resultado = respuesta->opcode;
    destruir_paquete(respuesta);

    return resultado;
}

t_opcode storage_write_block(uint32_t query_id, const char *file, const char *tag, int page_number, const void *src_buffer, int block_size) {
    t_paquete *paquete = crear_paquete(WRITE_BLOCK);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, page_number);

    cargar_bytes_al_buffer(paquete->buffer, src_buffer, block_size);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);
    t_opcode resultado = respuesta->opcode;
    destruir_paquete(respuesta);

    return resultado;
}

t_paquete *storage_read_block(uint32_t query_id, const char *file, const char *tag, int page_number, int block_size) {

    t_paquete *paquete = crear_paquete(READ_BLOCK);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, (char *)file);
    cargar_string_al_buffer(paquete->buffer, (char *)tag);
    cargar_int_al_buffer(paquete->buffer, page_number);

    enviar_paquete(paquete, *socket_storage);
    destruir_paquete(paquete);

    t_paquete *respuesta = recibir_paquete(*socket_storage);

    return respuesta;
}

/*****************************************/

void master_send_read(uint32_t query_id, char *file, char *tag, int leidos, const void *contenido) {
    t_paquete *paquete = crear_paquete(LECTURA_REALIZADA);

    cargar_int_al_buffer(paquete->buffer, (int)query_id);
    cargar_string_al_buffer(paquete->buffer, file);
    cargar_string_al_buffer(paquete->buffer, tag);
    cargar_bytes_al_buffer(paquete->buffer, contenido, leidos);

    enviar_paquete(paquete, *socket_master);
    destruir_paquete(paquete);
}

void master_notify_end(t_opcode origen, t_opcode razon, int query_id) {

    t_paquete *paquete = crear_paquete(origen);

    cargar_int_al_buffer(paquete->buffer, query_id);
    cargar_int_al_buffer(paquete->buffer, razon);

    enviar_paquete(paquete, *socket_master);
    destruir_paquete(paquete);
}