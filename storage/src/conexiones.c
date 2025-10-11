#include "../include/conexiones.h"

void inicializar_conexiones_storage() {

    // Iniciamos el servidor
    fd_storage = iniciar_servidor(PUERTO_ESCUCHA, logger_storage);
    log_info(logger_storage, "Aguardando clientes...");

    // Gestionamos las conexiones
    gestionar_clientes();
}

void gestionar_clientes() {

    while(1) {
        // Esperamos a un cliente
        int fd_cliente = esperar_cliente(fd_storage, logger_storage);

        // Recibir HANDSHAKE
        t_paquete *handshake_data;
<<<<<<< HEAD
        handshake_data = recibir_paquete(fd_cliente);
        if(handshake_data->codigo_operacion == HANDSHAKE) {

            int tipo_cliente = extraer_int_de_buffer(handshake_data->buffer);
            switch(tipo_cliente) {
            case WORKER:

                int id_worker = extraer_int_de_buffer(handshake_data->buffer);
=======
        handshake_data = recibir_paquete(fd_cliente); // TODO: chequear error
        if(handshake_data->opcode == HANDSHAKE) {

            int tipo_cliente;
            extraer_int_de_buffer(handshake_data->buffer, &tipo_cliente); // TODO: chequear error
            switch(tipo_cliente) {
            case WORKER:

                int id_worker;
                extraer_int_de_buffer(handshake_data->buffer, &id_worker); // TODO: chequear error
>>>>>>> 2d17aa1f9ff580bdae6c10a87afd94e8bbf294a0
                q_workers++;
                log_info(logger_storage, "Se conectó un worker. ID: %d. Cantidad de workers conectados: %d. Creando hilo para su conexion...", id_worker, q_workers);

                // Reservar memoria para pasar el socket al hilo
                int *worker_socket = malloc(sizeof(int));
                *worker_socket = fd_cliente;

                pthread_t worker_tid;
                if(pthread_create(&worker_tid, NULL, atender_conexion_worker, (void *)worker_socket) != 0) {
                    log_error(logger_storage, "Error creando el hilo para Worker");
                    free(worker_socket);
                    close(fd_cliente);
                    exit(EXIT_FAILURE);
                }

                pthread_detach(worker_tid);
                log_info(logger_storage, "Hilo para el Worker creado.");
                destruir_paquete(handshake_data);
                break;

            default:

                log_warning(logger_storage, "Cliente desconocido, cerrando conexión...");
                close(fd_cliente);
                destruir_paquete(handshake_data);
                break;
            }

        } else {

            log_warning(logger_storage, "No se recibió handshake, cerrando conexión...");
            close(fd_cliente);
            destruir_paquete(handshake_data);
        }
    }
}

<<<<<<< HEAD
void *atender_conexion_worker(void *socket_worker) {
    int fd_worker = *((int *)socket_worker); //
    free(socket_worker);                     // Liberar la memoria del puntero

    // Bucle principal para atender peticiones del Worker
    while(1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

=======
void *atender_conexion_worker(void *worker_socket_ptr) {

    int fd_worker = *((int *)worker_socket_ptr);
    free(worker_socket_ptr); // Liberar la memoria del puntero

    // Bucle principal para atender peticiones del Worker
    while(1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

>>>>>>> 2d17aa1f9ff580bdae6c10a87afd94e8bbf294a0
        if(paquete == NULL) {
            log_error(logger_storage, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

<<<<<<< HEAD
        switch(paquete->codigo_operacion) {
        // TODO
        case HANDSHAKE_BLOCKSIZE: {
            log_info(logger_storage, "worker pidio BLOCK_SIZE");
            // tomo valor de la config:

            int block_size = config_get_int_value(config_storage, "BLOCK_SIZE");

            t_paquete *respuesta = crear_paquete(OP_BLOCKSIZE_RESPONSE);
            agregar_a_paquete(respuesta, &block_size, sizeof(int));
            enviar_paquete(respuesta, fd_worker);
            destruir_paquete(respuesta);
            break;
        }
        case OP_CREATE_FILE: { // Deserializo nombre de archivo
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);

            log_info(logger_storage, "##%d - File Creado%s:%s", query_id, file, tag);
            // Por ahora sólo responde OK
            enviar_codigo_operacion(fd_worker, OP_OK);
            free(file);
            free(tag);
            break;
        }
        case OP_TRUNCATE_FILE: {
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            int tamanio = extraer_int_de_buffer(paquete->buffer);
            log_info(logger_storage, "##%d - File Truncado %s:%s - Tamaño: %d", query_id, file, tag, tamanio);
            enviar_codigo_operacion(fd_worker, OP_OK);

            free(file);
            free(tag);
            break;
        }
        case OP_CREATE_TAG: {
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag_src = extraer_string_de_buffer(paquete->buffer);
            char *tag_dest = extraer_string_de_buffer(paquete->buffer);

            log_info(logger_storage, "##%d - Tag creado %s:%s (copia de %s)", query_id, file, tag_dest, tag_src);

            // para CP3: copiar directorio tag_src a tag_dest y poner estado WIP
            responder_ok(fd_worker);

            free(file);
            free(tag_src);
            free(tag_dest);
            break;
        }
        case OP_COMMIT_TAG: {
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);

            log_info(logger_storage, "##%d - Commit de File:Tag %s:%s", query_id, file, tag);

            // para CP3: cambiar metadata a COMMITED y hacer deduplicación por hash
            responder_ok(fd_worker);

            free(file);
            free(tag);
            break;
        }

        case OP_DELETE_TAG: {
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);

            log_info(logger_storage, "##%d - Tag Eliminado %s:%s", query_id, file, tag);

            // para CP3: eliminar directorio y liberar bloques si corresponde
            responder_ok(fd_worker);

            free(file);
            free(tag);
            break;
        }

        case OP_WRITE_BLOCK: {
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            int bloque_logico = extraer_int_de_buffer(paquete->buffer);
            char *data = extraer_string_de_buffer(paquete->buffer);

            log_info(logger_storage, "##%d - Bloque Lógico Escrito %s:%s - Número de Bloque: %d",
                     query_id, file, tag, bloque_logico);

            // para CP3: escribir en bloque físico correspondiente
            responder_ok(fd_worker);

            free(file);
            free(tag);
            free(data);
            break;
        }

        case OP_READ_BLOCK: {
            int query_id = extraer_int_de_buffer(paquete->buffer);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            int bloque_logico = extraer_int_de_buffer(paquete->buffer);

            log_info(logger_storage, "##%d - Bloque Lógico Leído %s:%s - Número de Bloque: %d",
                     query_id, file, tag, bloque_logico);

            char dummy[BLOCK_SIZE];
            memset(dummy, 'A', BLOCK_SIZE);
            enviar_buffer(fd_worker, dummy, BLOCK_SIZE);

            free(file);
            free(tag);
            break;
        }
        default: {
            log_warning(logger_storage, "Operación no reconocida: %d", paquete->codigo_operacion);
            responder_error(fd_worker);
            destruir_paquete(paquete);
            break;
            close(fd_worker);
            q_workers--;
            log_info(logger_storage, "Conexión cerrada con Worker. Cantidad de workers conectados: %d", q_workers); // Aca agregar el ID del Worker
            return NULL;
        }
            return NULL;
        }
    }
=======
        switch(paquete->opcode) {
        // TODO
        default:
            log_info(logger_storage, "Operación recibida: %d", paquete->opcode);
            // log_warning(logger_storage, "Operación no reconocida: %d", paquete->opcode);
            break;
        }

        destruir_paquete(paquete);
    }

    close(fd_worker);
    q_workers--;
    log_info(logger_storage, "Conexión cerrada con Worker. Cantidad de workers conectados: %d", q_workers); // Aca agregar el ID del Worker
    return NULL;
>>>>>>> 2d17aa1f9ff580bdae6c10a87afd94e8bbf294a0
}
void responder_ok(int fd) {
    t_paquete *respuesta = crear_paquete(OP_OK);
    enviar_paquete(respuesta, fd);
    destruir_paquete(respuesta);
}

void responder_error(int fd) {
    t_paquete *respuesta = crear_paquete(OP_ERROR);
    enviar_paquete(respuesta, fd);
    destruir_paquete(respuesta);
}