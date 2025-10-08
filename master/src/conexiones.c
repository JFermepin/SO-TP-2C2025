#include "../include/conexiones.h"
#include "../include/planificadores.h"
#include "../include/atender_query.h"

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
                uint32_t nuevo_query_id = generar_query_id();
                uint32_t nuevo_nivel_multiprocesamiento = aumentarNivelMultiprocesamiento();
                log_info(logger_master, "Se conectó un Query Control para ejecutar la Query: %s con prioridad: %d,- ID asignado: %d Nivel de multiprocesamiento %d", archivo_query, prioridad, nuevo_query_id, nuevo_nivel_multiprocesamiento);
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
