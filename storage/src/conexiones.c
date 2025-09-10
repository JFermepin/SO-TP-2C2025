#include "../include/conexiones.h"

void inicializar_conexiones_storage(){

    //Iniciamos el servidor
    fd_storage = iniciar_servidor(PUERTO_ESCUCHA, logger_storage);
    log_info(logger_storage, "Aguardando clientes...");

    //Gestionamos las conexiones
    gestionar_clientes();
}

void gestionar_clientes(){

    while (1)
    {
        //Esperamos a un cliente
        int fd_cliente = esperar_cliente(fd_storage, logger_storage);

        //Recibir HANDSHAKE
        t_paquete* handshake_data;
        handshake_data = recibir_paquete(fd_cliente);
        if(handshake_data->codigo_operacion == HANDSHAKE){

            int tipo_cliente = extraer_int_de_buffer(handshake_data->buffer);
            switch (tipo_cliente) {
            case WORKER:
                
                int id_worker = extraer_int_de_buffer(handshake_data->buffer);
                q_workers++;
                log_info(logger_storage, "Se conectó un worker. ID: %d. Cantidad de workers conectados: %d. Creando hilo para su conexion...", id_worker, q_workers);

                //Reservar memoria para pasar el socket al hilo
                int* worker_socket = malloc(sizeof(int));
                *worker_socket = fd_cliente;

                pthread_t worker_tid;
                if (pthread_create(&worker_tid, NULL, atender_conexion_worker, (void*) worker_socket) != 0) {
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

        }else{

            log_warning(logger_storage, "No se recibió handshake, cerrando conexión...");
            close(fd_cliente);
            destruir_paquete(handshake_data);

        }
    }
}

void* atender_conexion_worker(void* worker_socket_ptr){

    int fd_worker = *((int*)worker_socket_ptr);
    free(worker_socket_ptr);  //Liberar la memoria del puntero

    //Bucle principal para atender peticiones del Worker
    while (1) {
        t_paquete* paquete = recibir_paquete(fd_worker);
        
        if (paquete == NULL) {
            log_error(logger_storage, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }
        
        switch (paquete->codigo_operacion) {
        //TODO
        default:
            log_info(logger_storage, "Operación recibida: %d", paquete->codigo_operacion);            
            //log_warning(logger_storage, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }
        
        destruir_paquete(paquete);
    }
    
    close(fd_worker);
    q_workers--;
    log_info(logger_storage, "Conexión cerrada con Worker. Cantidad de workers conectados: %d", q_workers); //Aca agregar el ID del Worker
    return NULL;
}
