#include "../include/init_storage.h"
#include "../include/conexiones.h"
#include "../include/file_system.h"

void inicializar_storage() {
    inicializar_config_storage();
    inicializar_logger_storage();
    if(strcmp(FRESH_START, "Y") == 0) {
        inicializar_estructura_fs();
    }
    inicializar_conexiones_storage();
}

void inicializar_logger_storage() {
    // Creacion de logger
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_storage = log_create("storage.log", "STORAGE_LOG", 1, log_level);
    if(logger_storage == NULL) {
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_storage() {
    // Creacion de config
    config_storage = config_create("storage.config");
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
void inicializar_estructura_fs() {
    log_info(logger_storage, "FRESH_START=Y -> creando estructura de FS en %s", PUNTO_MONTAJE);

    char path_metadata[256];
    snprintf(path_metadata, sizeof(path_metadata), "%s/metadata", PUNTO_MONTAJE);
    mkdir(PUNTO_MONTAJE, 0777);
    mkdir(path_metadata, 0777);

    // Crear superblock.config
    char path_superblock[256];
    snprintf(path_superblock, sizeof(path_superblock), "%s/superblock.config", path_metadata);

    FILE *superblock = fopen(path_superblock, "w");
    fprintf(superblock, "BLOCK_SIZE=%s\n", config_get_string_value(config_storage, "BLOCK_SIZE"));
    fprintf(superblock, "BLOCKS=%s\n", config_get_string_value(config_storage, "BLOCKS"));
    fprintf(superblock, "MAGIC_NUMBER=MoD\n");
    fclose(superblock);

    // Crear directorios blocks y files
    char path_blocks[256], path_files[256];
    snprintf(path_blocks, sizeof(path_blocks), "%s/blocks", PUNTO_MONTAJE);
    snprintf(path_files, sizeof(path_files), "%s/files", PUNTO_MONTAJE);
    mkdir(path_blocks, 0777);
    mkdir(path_files, 0777);

    log_info(logger_storage, "Estructura de FS inicializada correctamente");
}
