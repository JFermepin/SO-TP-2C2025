#include "../include/atender_query.h"
#include "../include/estructuras.h"

void *atender_conexion_query_control(void *query_ptr) {

    t_query *query = (t_query*)query_ptr;
    int fd = query -> fd_query_control;

    // Bucle principal para atender peticiones del Query Control
    while (1) {
        t_paquete *paquete = recibir_paquete(fd);

        if (paquete == NULL) {
            log_error(logger_master, "Error al recibir paquete de Worker o cliente desconectado");
            break;
        }

        switch (paquete->codigo_operacion) {
            case DESCONEXION_QUERY:
        break;
        default:
            log_info(logger_master, "Operación recibida: %d", paquete->codigo_operacion);
            // log_warning(logger_master, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }

        destruir_paquete(paquete);
    }

    close(fd);
    log_info(logger_master, "Conexión cerrada con Query Control.");
    free(query->path_archivo);
    free(query);
    return NULL;
}
