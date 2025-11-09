#include "../include/init_storage.h"
#include "../include/conexiones.h"
#include "../include/file_system.h"

/*********************************************/
// Funciones de inicializacion del storage
/*********************************************/

void inicializar_storage() {
    inicializar_config_storage();
    inicializar_logger_storage();
    inicializar_fs();
    inicializar_conexiones_storage(); // inicia el servidor y espera los workers
}

void inicializar_logger_storage() {
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_storage = log_create("storage.log", "STORAGE_LOG", 1, log_level);
    if(logger_storage == NULL) {
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_storage() {
    config_storage = config_create("storage.config"); // TODO agregar variable global path del storage que viene por parametro

    if(config_storage == NULL) {
        perror("Error en la creacion del config.");
        abort();
    }

    PUERTO_ESCUCHA = config_get_string_value(config_storage, "PUERTO_ESCUCHA");
    FRESH_START = config_get_string_value(config_storage, "FRESH_START");
    PUNTO_MONTAJE = config_get_string_value(config_storage, "PUNTO_MONTAJE");
    RETARDO_OPERACION = config_get_string_value(config_storage, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_string_value(config_storage, "RETARDO_ACCESO_BLOQUE");
    LOG_LEVEL = config_get_string_value(config_storage, "LOG_LEVEL");
}

void inicializar_fs() {

    inicializar_paths();

    if(FRESH_START) {
        log_info(logger_storage, "FRESH_START = TRUE: se inicializa FS nuevo en %s", PUNTO_MONTAJE);
        formatear_fs();
    } else {
        log_info(logger_storage, "FRESH_START = FALSE: se mantiene FS existente");
        leer_superblock(); // Leo el superblock para saber FS_SIZE y BLOCK_SIZE
        // TODO
    }
}

void inicializar_paths() {
    // Paths principales
    PATH_PHYSICAL_BLOCKS = string_from_format("%s/physical_blocks/", PUNTO_MONTAJE);
    PATH_FILES = string_from_format("%s/files/", PUNTO_MONTAJE);
    PATH_BITMAP = string_from_format("%s/bitmap.bin", PUNTO_MONTAJE);
    PATH_BLOCKS_HASH = string_from_format("%s/blocks_hash_index.config", PUNTO_MONTAJE);
}