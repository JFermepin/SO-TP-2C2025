#include "../include/conexiones.h"

int inicializar_conexiones_query_control() {
    if(conectarse_a_master() == -1)
        return -1;
    return 0;
}

int conectarse_a_master() {

    log_debug(logger_query_control, "Conectandose a Master...");

    // Conectar como cliente a Master
    int fd_servidor = crear_conexion(IP_MASTER, PUERTO_MASTER, logger_query_control);
    if(fd_servidor == -1) {
        log_error(logger_query_control, "No se pudo conectar con el Master %s:%s", IP_MASTER, PUERTO_MASTER);
        return -1;
    }

    log_info(logger_query_control, "## Conexión al Master exitosa. IP: %s, Puerto: %s", IP_MASTER, PUERTO_MASTER);

    // Enviar Handshake a Master (Prioridad e ID)
    if(handshake(fd_servidor) == -1) {
        log_error(logger_query_control, "Error al realizar handshake con Master");
        close(fd_servidor);
        return -1;
    }

    log_info(logger_query_control, "## Solicitud de ejecución de Query: %s, prioridad: %d", ARCHIVO_QUERY, PRIORIDAD);

    // Reservar memoria para pasar el socket al hilo
    socket_master = malloc(sizeof(int));
    if(socket_master == NULL) {
        log_error(logger_query_control, "Error al reservar memoria para el socket del Master");
        close(fd_servidor);
        return -1;
    }

    *socket_master = fd_servidor;

    if(atender_conexion_master() == -1) { // No es necesario crear un hilo aparte.
        log_error(logger_query_control, "Error al atender conexión con Master");
        close(fd_servidor);
        free(socket_master);
        return -1;
    }

    return 0;
}

int atender_conexion_master() {
    int seguir = 1;
    int exit_code = 0;

    // Bucle principal para atender peticiones del Master
    while(seguir) {
        t_paquete *paquete = recibir_paquete(*socket_master);
        if(paquete == NULL) {
            log_error(logger_query_control, "Error al recibir paquete de Master o cliente desconectado");
            exit_code = -1;
            break;
        }

        switch(paquete->opcode) {
        case LECTURA_REALIZADA:
            int query_id;
            uint32_t data_size;
            extraer_int_de_buffer(paquete->buffer, &query_id);
            char *file = extraer_string_de_buffer(paquete->buffer);
            char *tag = extraer_string_de_buffer(paquete->buffer);
            void *data = extraer_bytes_del_buffer(paquete->buffer, &data_size);
            log_info(logger_query_control, "## Lectura realizada: File <%s:%s>, contenido: %.*s", file, tag, data_size, (char *)data);
            free(data);
            free(file);
            free(tag);
            break;
        case QUERY_COMPLETADA:
            log_info(logger_query_control, "## Query Finalizada - OK");
            seguir = 0;
            break;
        case WORKER_DESCONECTADO:
            log_info(logger_query_control, "## Query Finalizada - Worker Desconectado");
            seguir = 0;
            break;
        case QUERY_ERROR_STORAGE:
            int query_id_error;
            extraer_int_de_buffer(paquete->buffer, &query_id_error);
            t_opcode error_code;
            extraer_int_de_buffer(paquete->buffer, (int *)&error_code);
            
            switch(error_code) {
                case FILE_TAG_NOT_FOUND:
                    log_info(logger_query_control, "## Query Finalizada - Error en Storage: File/ Tag no existe");
                    break;
                case FILE_TAG_ALREADY_EXISTS:
                    log_info(logger_query_control, "## Query Finalizada - Error en Storage: File / Tag ya existe");
                    break;
                case NOT_ENOUGH_SPACE:
                    log_info(logger_query_control, "## Query Finalizada - Error en Storage: No hay espacio suficiente");
                    break;
                case WRITING_NOT_ALLOWED:
                    log_info(logger_query_control, "## Query Finalizada - Error en Storage: Escritura no permitida");
                    break;
                case OFF_LIMITS:
                    log_info(logger_query_control, "## Query Finalizada - Error en Storage: Lectura o escritura fuera de límites");
                    break;
                default:
                    log_info(logger_query_control, "## Query Finalizada - Error en Storage: Código desconocido ");
                    break;
            }
            seguir = 0;
            break;
        default:
            log_warning(logger_query_control, "Operación no reconocida: %d", paquete->opcode);
            break;
        }

        destruir_paquete(paquete);
    }

    close(*socket_master);
    log_debug(logger_query_control, "Conexión cerrada con Master");
    return exit_code;
}

int handshake(int fd_servidor) {
    t_modulo modulo = QUERY_CONTROL;
    t_paquete *handshake_data = crear_paquete(HANDSHAKE);
    if(handshake_data == NULL) {
        log_error(logger_query_control, "Error al crear paquete de handshake");
        return -1;
    }

    if(cargar_int_al_buffer(handshake_data->buffer, (int)modulo) == -1) {
        log_error(logger_query_control, "Error al cargar modulo en buffer");
        destruir_paquete(handshake_data);
        return -1;
    }
    if(cargar_int_al_buffer(handshake_data->buffer, PRIORIDAD) == -1) {
        log_error(logger_query_control, "Error al cargar prioridad en buffer");
        destruir_paquete(handshake_data);
        return -1;
    }
    if(cargar_string_al_buffer(handshake_data->buffer, ARCHIVO_QUERY) == -1) {
        log_error(logger_query_control, "Error al cargar path en buffer");
        destruir_paquete(handshake_data);
        return -1;
    }

    if(enviar_paquete(handshake_data, fd_servidor) == -1) {
        log_error(logger_query_control, "Error al enviar paquete de handshake");
        destruir_paquete(handshake_data);
        return -1;
    }

    destruir_paquete(handshake_data);
    return 0;
}