#include "../include/conexiones.h"

void inicializar_conexiones_master() {

    // Iniciamos el servidor
    fd_master = iniciar_servidor(PUERTO_ESCUCHA, logger_master);
    if (fd_master == -1) {
        log_error(logger_master, "No se pudo iniciar el servidor. Cerrando...");
        exit(EXIT_FAILURE); // cambiar a un return -1
    }

    log_info(logger_master, "Aguardando clientes...");

    // Gestionamos las conexiones
    gestionar_clientes();
}

void gestionar_clientes() {

    while (1) {
        // Esperamos a un cliente
        int fd_cliente = esperar_cliente(fd_master, logger_master);

        // Recibir HANDSHAKE
        t_paquete *handshake_data;
        handshake_data = recibir_paquete(fd_cliente);
        // agregar chequeo de NULL

        if (handshake_data->codigo_operacion == HANDSHAKE) {

            // pasar deserializacion a funcion aparte???
            int tipo_cliente = extraer_int_de_buffer(handshake_data->buffer);
            switch (tipo_cliente) {
            case QUERY_CONTROL:

                int prioridad = extraer_int_de_buffer(handshake_data->buffer);
                char *archivo_query = extraer_string_de_buffer(handshake_data->buffer);
                log_info(logger_master, "Se conectó un Query Control. Path del archivo: %s. Prioridad: %d. Creando hilo para su conexion...", archivo_query, prioridad);
                free(archivo_query);

                // Reservar memoria para pasar el socket al hilo
                int *query_control_socket = malloc(sizeof(int));
                *query_control_socket = fd_cliente;

                pthread_t query_control_tid;
                // create detached thread??
                if (pthread_create(&query_control_tid, NULL, atender_conexion_query_control, (void *)query_control_socket) != 0) {
                    log_error(logger_master, "Error creando el hilo para Query Control");
                    free(query_control_socket);
                    close(fd_cliente);
                    exit(EXIT_FAILURE);
                }

                pthread_detach(query_control_tid);
                log_info(logger_master, "Hilo para el Query Control creado.");
                destruir_paquete(handshake_data);
                break;

            case WORKER:

                int id_worker = extraer_int_de_buffer(handshake_data->buffer);
                log_info(logger_master, "Se conectó un worker. ID: %d. Creando hilo para su conexion...", id_worker);

                // Reservar memoria para pasar el socket al hilo
                int *worker_socket = malloc(sizeof(int));
                *worker_socket = fd_cliente;

                pthread_t worker_tid;
                // create detached thread??
                if (pthread_create(&worker_tid, NULL, atender_conexion_worker, (void *)worker_socket) != 0) {
                    log_error(logger_master, "Error creando el hilo para Worker");
                    free(worker_socket);
                    close(fd_cliente);
                    exit(EXIT_FAILURE);
                }

                pthread_detach(worker_tid);
                log_info(logger_master, "Hilo para el Worker creado.");
                destruir_paquete(handshake_data);
                break;

            default:

                log_warning(logger_master, "Cliente desconocido, cerrando conexión...");
                close(fd_cliente);
                destruir_paquete(handshake_data);
                break;
            }

        } else {

            log_warning(logger_master, "No se recibió handshake, cerrando conexión...");
            close(fd_cliente);
            destruir_paquete(handshake_data);
        }
    }
}

void *atender_conexion_worker(void *worker_socket_ptr) {

    int fd_worker = *((int *)worker_socket_ptr);
    free(worker_socket_ptr); // Liberar la memoria del puntero

    // Bucle principal para atender peticiones del Worker
    while (1) {
        t_paquete *paquete = recibir_paquete(fd_worker);

        if (paquete == NULL) {
            log_error(logger_master, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

        switch (paquete->codigo_operacion) {
        // TODO
        default:
            log_info(logger_master, "Operación recibida: %d", paquete->codigo_operacion);
            // log_warning(logger_master, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }

        destruir_paquete(paquete);
    }

    close(fd_worker);
    log_info(logger_master, "Conexión cerrada con Worker."); // Aca agregar el ID del Worker
    return NULL;
}

void *atender_conexion_query_control(void *query_control_socket_ptr) {

    int fd_query_control = *((int *)query_control_socket_ptr);
    free(query_control_socket_ptr); // Liberar la master del puntero

    // Bucle principal para atender peticiones del Query Control
    while (1) {
        t_paquete *paquete = recibir_paquete(fd_query_control);

        if (paquete == NULL) {
            log_error(logger_master, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

        switch (paquete->codigo_operacion) {
        // TODO
        default:
            log_info(logger_master, "Operación recibida: %d", paquete->codigo_operacion);
            // log_warning(logger_master, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }

        destruir_paquete(paquete);
    }

    close(fd_query_control);
    log_info(logger_master, "Conexión cerrada con Query Control.");
    return NULL;
}
