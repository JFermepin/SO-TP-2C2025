#include "../include/conexiones.h"
#include "../include/operaciones.h"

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
        handshake_data = recibir_paquete(fd_cliente); // TODO: chequear error
        if(handshake_data->opcode == HANDSHAKE) {

            int tipo_cliente;
            extraer_int_de_buffer(handshake_data->buffer, &tipo_cliente); // TODO: chequear error
            switch(tipo_cliente) {
            case WORKER:

                int id_worker;
                extraer_int_de_buffer(handshake_data->buffer, &id_worker); // TODO: chequear error
                Q_WORKERS++;
                log_info(logger_storage, "##Se conecta el Worker %d - Cantidad de Workers: %d", id_worker, Q_WORKERS);

                // Envio block_size
                t_paquete *p = crear_paquete(HANDSHAKE);
                cargar_int_al_buffer(p->buffer, BLOCK_SIZE);
                enviar_paquete(p, fd_cliente);
                destruir_paquete(p);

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

void *atender_conexion_worker(void *socket_worker) {
    int fd_worker = *((int *)socket_worker); //
    free(socket_worker);                     // Liberar la memoria del puntero

    // Bucle principal para atender peticiones del Worker
    while(1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

        if(paquete == NULL) {
            log_error(logger_storage, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }
        t_opcode resultado = OK;
        int query_id;
        switch(paquete->opcode) {
        // TODO
        // case HANDSHAKE_BLOCKSIZE: {
        //     log_info(logger_storage, "worker pidio BLOCK_SIZE");
        //     // tomo valor de la config:

        //     int block_size = config_get_int_value(config_storage, "BLOCK_SIZE");

        //     t_paquete *respuesta = crear_paquete(OP_BLOCKSIZE_RESPONSE);
        //     cargar_int_al_buffer(respuesta->buffer, block_size);
        //     enviar_paquete(respuesta, fd_worker);
        //     destruir_paquete(respuesta);
        //     break;
        // }
        case CREATE_FILE: { // Deserializo nombre de archivo

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);

            // log_info(logger_storage, "##%d - File Creado%s:%s", query_id, file, tag);
            //  Por ahora sólo responde OK

            resultado = crear_file(query_id, file, tag);
            enviar_codigo_operacion(fd_worker, resultado);

            free(file);
            free(tag);
            break;
        }
        case TRUNCATE_FILE: {

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            int tamanio;
            extraer_int_de_buffer(paquete->buffer, &tamanio);
            // log_info(logger_storage, "##%d - File Truncado %s:%s - Tamaño: %d", query_id, file, tag, tamanio);

            resultado = truncar_file(query_id, file, tag, tamanio);

            enviar_codigo_operacion(fd_worker, resultado);

            free(file);
            free(tag);
            break;
        }
        case CREATE_TAG: {

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file_origen = extraer_string_de_buffer(paquete->buffer);
            char *tag_src = extraer_string_de_buffer(paquete->buffer);
            char *file_destino = extraer_string_de_buffer(paquete->buffer);
            char *tag_dest = extraer_string_de_buffer(paquete->buffer);

            // log_info(logger_storage, "##%d - Tag creado %s:%s (copia de %s)", query_id, file, tag_dest, tag_src);

            resultado = tag_file(query_id, file_origen, tag_src, file_destino, tag_dest);

            enviar_codigo_operacion(fd_worker, resultado);

            free(file_origen);
            free(tag_src);
            free(file_destino);
            free(tag_dest);
            break;
        }
        case COMMIT_TAG: {

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);

            // log_info(logger_storage, "##%d - Commit de File:Tag %s:%s", query_id, file, tag);
            resultado = commit_tag(query_id, file, tag);

            enviar_codigo_operacion(fd_worker, resultado);

            free(file);
            free(tag);
            break;
        }

        case DELETE_TAG: {

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);

            // log_info(logger_storage, "##%d - Tag Eliminado %s:%s", query_id, file, tag);
            resultado = eliminar_tag(query_id, file, tag);

            enviar_codigo_operacion(fd_worker, resultado);

            free(file);
            free(tag);
            break;
        }

        case WRITE_BLOCK: {

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            int bloque_logico;
            extraer_int_de_buffer(paquete->buffer, &bloque_logico);
            char *data = extraer_string_de_buffer(paquete->buffer);

            // Extraer el bloque de datos binarios
            data = paquete->buffer->stream + paquete->buffer->offset;
            paquete->buffer->offset += BLOCK_SIZE;

            resultado = escribir_bloque(query_id, file, tag, data, bloque_logico);

            enviar_codigo_operacion(fd_worker, resultado);

            free(file);
            free(tag);
            // free(data); data no tiene que ser liberado manualmente
            break;
        }

        case READ_BLOCK: {

            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            int bloque_logico;
            extraer_int_de_buffer(paquete->buffer, &bloque_logico);

            log_info(logger_storage, "##%d - Bloque Lógico Leído %s:%s - Número de Bloque: %d",
                     query_id, file, tag, bloque_logico);

            char dummy[BLOCK_SIZE];
            memset(dummy, 'A', BLOCK_SIZE);
            
            t_paquete *respuesta = crear_paquete(ENVIO_BLOQUE);
            cargar_string_al_buffer(respuesta->buffer, dummy);
            enviar_paquete(respuesta, fd_worker);
            destruir_paquete(respuesta);

            free(file);
            free(tag);
            break;
        }
        default: {
            log_warning(logger_storage, "Operación no reconocida: %d", paquete->opcode);
            enviar_codigo_operacion(fd_worker, OPERACION_DESCONOCIDA);
            break;
        }
        }
        destruir_paquete(paquete);
    }
    close(fd_worker);
    Q_WORKERS--;
    log_info(logger_storage, "##Se desconecta el Worker %d - Cantidad de Workers: %d", fd_worker, Q_WORKERS);
    return NULL;
}

// void responder_ok(int fd) {
//     t_paquete *respuesta = crear_paquete(OP_OK);
//     enviar_paquete(respuesta, fd);
//     destruir_paquete(respuesta);
// }

// void responder_error(int fd) {
//     t_paquete *respuesta = crear_paquete(OP_ERROR);
//     enviar_paquete(respuesta, fd);
//     destruir_paquete(respuesta);
// }
