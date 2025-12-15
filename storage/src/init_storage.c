#include "../include/init_storage.h"
#include "../include/conexiones.h"
#include "../include/file_system.h"

/*********************************************/
// Funciones de inicializacion del storage
/*********************************************/

void inicializar_storage(char *archivo_config) {
    inicializar_config_storage(archivo_config);
    inicializar_logger_storage();
    inicializar_semaforos();
    inicializar_fs();
}

void inicializar_logger_storage() {
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_storage = log_create("storage.log", "STORAGE_LOG", 1, log_level);
    if(logger_storage == NULL) {
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_storage(char *archivo_config) {
    char* path = string_from_format("configs/%s", archivo_config);
    // Creacion de config
    config_storage = config_create(path);

    if(config_storage == NULL) {
        perror("Error en la creacion del config.");
        abort();
    }

    PUERTO_ESCUCHA = config_get_string_value(config_storage, "PUERTO_ESCUCHA");
    FRESH_START = config_get_string_value(config_storage, "FRESH_START");
    PUNTO_MONTAJE = config_get_string_value(config_storage, "PUNTO_MONTAJE");
    RETARDO_OPERACION = config_get_int_value(config_storage, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_int_value(config_storage, "RETARDO_ACCESO_BLOQUE");
    LOG_LEVEL = config_get_string_value(config_storage, "LOG_LEVEL");

    free(path);
}

void inicializar_semaforos() {
    pthread_mutex_init(&mutex_bitmap, NULL);
    pthread_mutex_init(&mutex_dict_locks_tags, NULL);
    pthread_rwlock_init(&lock_tabla_hash, NULL);
    dict_locks_tags = dictionary_create();
}

void inicializar_fs() {

    inicializar_paths();

    if(strcmp(FRESH_START, "TRUE") == 0) {
        log_info(logger_storage, "FRESH_START = TRUE: se inicializa FS nuevo en %s", PUNTO_MONTAJE);
        formatear_fs();
    } else {
        log_info(logger_storage, "FRESH_START = FALSE: se mantiene FS existente");
        comprobar_fs();
    }
}

void inicializar_paths() {
    // Paths principales
    PATH_PHYSICAL_BLOCKS = string_from_format("%s/physical_blocks/", PUNTO_MONTAJE);
    PATH_FILES = string_from_format("%s/files/", PUNTO_MONTAJE);
    PATH_BITMAP = string_from_format("%s/bitmap.bin", PUNTO_MONTAJE);
    PATH_BLOCKS_HASH = string_from_format("%s/blocks_hash_index.config", PUNTO_MONTAJE);
}
