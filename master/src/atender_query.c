#include "../include/atender_query.h"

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
