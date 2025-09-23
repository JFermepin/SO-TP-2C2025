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
        handshake_data = recibir_paquete(fd_cliente);
        if(handshake_data->codigo_operacion == HANDSHAKE) {

            int tipo_cliente = extraer_int_de_buffer(handshake_data->buffer);
            switch(tipo_cliente) {
            case WORKER:

                int id_worker = extraer_int_de_buffer(handshake_data->buffer);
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

void *atender_conexion_worker(void *socket_worker) {
    // el socket tendria que cambiarlo de la manera que lo recibe
    int fd_worker = *((int *)socket_worker); //
    free(socket_worker);                     // Liberar la memoria del puntero

    // Bucle principal para atender peticiones del Worker
    while(1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

        if(paquete == NULL) {
            log_error(logger_storage, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

        switch(paquete->codigo_operacion) {
        // TODO
        case HANDSHAKE_BLOCKSIZE:
            log_info(logger_storage, "worker pidio BLOCK_SIZE");
            // tomo valor de la config:

            int block_size = config_get_int_value(config_storage, "BLOCK_SIZE");

            t_paquete *respuesta = crear_paquete(OP_BLOCKSIZE_RESPONSE);
            agregar_a_paquete(respuesta, &block_size, sizeof(int));
            enviar_paquete(respuesta, fd_worker);
            destruir_paquete(respuesta);
            break;
        case CREATE:
            // Deserializás nombre de archivo
            char *nombre = extraer_string_de_buffer(paquete->buffer);
            log_info(logger_storage, "CREATE solicitado para archivo: %s", nombre);
            // Por ahora sólo responder OK
            enviar_codigo_operacion(fd_worker, OP_OK);
            free(nombre);
            break;

        case TRUNCATE:
            log_info(logger_storage, "TRUNCATE solicitado");
            enviar_codigo_operacion(fd_worker, OP_OK);
            break;

        case WRITE:
            log_info(logger_storage, "WRITE solicitado");
            enviar_codigo_operacion(fd_worker, OP_OK);
            break;

        case READ: {
            log_info(logger_storage, "READ solicitado");
            // Enviar datos dummy de tamaño fijo
            char dummy[] = "AAAAAAAA";
            t_paquete *paquete_read = crear_paquete(OP_READ);
            agregar_a_paquete(paquete_read, dummy, sizeof(dummy));
            enviar_paquete(paquete_read, fd_worker);
            destruir_paquete(paquete_read);
            break;
        }

        default:
            // log_info(logger_storage, "Operación recibida: %d", paquete->codigo_operacion);
            log_warning(logger_storage, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }

        destruir_paquete(paquete);
    }

    close(fd_worker);
    q_workers--;
    log_info(logger_storage, "Conexión cerrada con Worker. Cantidad de workers conectados: %d", q_workers); // Aca agregar el ID del Worker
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