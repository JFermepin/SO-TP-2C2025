#include "../include/atender_worker.h"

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
