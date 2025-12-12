#include "../include/init_query_control.h"
#include "../include/conexiones.h"

int inicializar_query_control(const char *config_path) {
    if(inicializar_config_query_control(config_path) == -1) {
        return -1;
    }

    if(inicializar_logger_query_control() == -1) {
        config_destroy(config_query_control);
        return -1;
    }

    if(inicializar_conexiones_query_control() == -1) {
        log_destroy(logger_query_control);
        config_destroy(config_query_control);
        return -1;
    }

    return 0;
}

int inicializar_logger_query_control() {
    // Creacion de logger
    t_log_level log_level = log_level_from_string(LOG_LEVEL);

    if(log_level == -1) {
        fprintf(stderr, "Error: Nivel de log inválido: %s\n", LOG_LEVEL);
        return -1;
    }

    char* log_name = string_from_format("query_control_%s.log", ARCHIVO_QUERY);

    logger_query_control = log_create(log_name, "QUERY_CONTROL_LOG", 1, log_level);
    if(logger_query_control == NULL) {
        fprintf(stderr, "Error en la creacion del logger.\n");
        return -1;
    }

    free(log_name);

    return 0;
}

int inicializar_config_query_control(const char *config_path) {
    // Creacion de config
    config_query_control = config_create((char *)config_path);
    if(config_query_control == NULL) {
        fprintf(stderr, "Error en la creacion de config, path: %s\n", config_path);
        return -1;
    }

    IP_MASTER = config_get_string_value(config_query_control, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config_query_control, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value(config_query_control, "LOG_LEVEL");

    if(IP_MASTER == NULL || PUERTO_MASTER == NULL || LOG_LEVEL == NULL) {
        fprintf(stderr, "Error: Faltan parámetros en el archivo de configuración.\n");
        config_destroy(config_query_control);
        return -1;
    }

    return 0;
}