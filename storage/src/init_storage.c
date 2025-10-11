#include "../include/init_storage.h"
#include "../include/conexiones.h"
#include "../include/file_system.h"

// int BLOCK_SIZE = 0;
// int FS_SIZE = 0;

void inicializar_storage() {
    inicializar_config_storage();
    inicializar_logger_storage();
    leer_superblock();
    inicializar_fs();
    inicializar_conexiones_storage(); // inicia el servidor y espera los workers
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

    // FS_SIZE = config_get_int_value(config_storage, "FS_SIZE");
    // BLOCK_SIZE = config_get_int_value(config_storage, "BLOCK_SIZE");
}
void inicializar_fs() {
    if(FRESH_START) {
        log_info(logger_storage, "FRESH_START=TRUE: se inicializa FS nuevo en %s", PUNTO_MONTAJE);
        formatear_fs();
    } else {
        log_info(logger_storage, "FRESH_START=FALSE: se mantiene FS existente");
        validar_superblock();
    }
}
void formatear_fs() {
    // Crear raíz y metadata
    mkdir(PUNTO_MONTAJE, 0777);
    char path_metadata[512];
    snprintf(path_metadata, sizeof(path_metadata), "%s/metadata", PUNTO_MONTAJE);
    mkdir(path_metadata, 0777);

    // Borrar estructuras viejas
    char path_blocks[512], path_files[512], path_bitmap[512], path_hashindex[512];
    snprintf(path_blocks, sizeof(path_blocks), "%s/physical_blocks", PUNTO_MONTAJE);
    snprintf(path_files, sizeof(path_files), "%s/files", PUNTO_MONTAJE);
    snprintf(path_bitmap, sizeof(path_bitmap), "%s/bitmap.bin", path_metadata);
    snprintf(path_hashindex, sizeof(path_hashindex), "%s/blocks_hash_index.config", path_metadata);

    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "rm -rf %s %s %s %s", path_blocks, path_files, path_bitmap, path_hashindex);
    system(cmd);

    // Crear bitmap con bloque 0 ocupado
    int blocks = FS_SIZE / BLOCK_SIZE;
    int bytes_bitmap = (blocks + 7) / 8;
    uint8_t *bits = calloc(bytes_bitmap, sizeof(uint8_t));
    bits[0] |= 0x80;
    FILE *bitmap = fopen(path_bitmap, "wb");
    fwrite(bits, 1, bytes_bitmap, bitmap);
    fclose(bitmap);
    free(bits);

    // Crear hash index vacío
    fclose(fopen(path_hashindex, "w"));

    // Crear physical_blocks y block0000.dat
    mkdir(path_blocks, 0777);
    char path_block0[512];
    snprintf(path_block0, sizeof(path_block0), "%s/block%04d.dat", path_blocks, 0);
    FILE *block0 = fopen(path_block0, "wb");
    for(int i = 0; i < BLOCK_SIZE; i++)
        fputc('0', block0);
    fclose(block0);

    // Crear files/initial_file/BASE/logical_blocks
    mkdir(path_files, 0777);
    char path_initial_base[512];
    snprintf(path_initial_base, sizeof(path_initial_base), "%s/initial_file/BASE/logical_blocks", path_files);
    char cmd2[1024];
    snprintf(cmd2, sizeof(cmd2), "mkdir -p %s", path_initial_base);
    system(cmd2);

    // Crear metadata.config
    char path_metadata_config[512];
    snprintf(path_metadata_config, sizeof(path_metadata_config), "%s/../metadata.config", path_initial_base);
    FILE *meta = fopen(path_metadata_config, "w");
    fprintf(meta, "TAMAÑO=%d\nBLOCKS=[0]\nESTADO=COMMITED\n", BLOCK_SIZE);
    fclose(meta);

    // Crear hardlink logical_blocks/000000.dat -> block0000.dat
    char path_logical0[512];
    snprintf(path_logical0, sizeof(path_logical0), "%s/000000.dat", path_initial_base);
    link(path_block0, path_logical0);

    log_info(logger_storage, "FS formateado correctamente: initial_file creado, bloque 0 ocupado");
}
void validar_superblock() {
    char path_superblock[256];
    snprintf(path_superblock, sizeof(path_superblock), "%s/metadata/superblock.config", PUNTO_MONTAJE);

    if(access(path_superblock, F_OK) != 0) { // verifica si existe el archivo
        log_error(logger_storage, "El archivo superblock.config no existe en %s", path_superblock);
        exit(EXIT_FAILURE);
    }

    t_config *superblock_config = config_create(path_superblock);
    if(superblock_config == NULL) {
        log_error(logger_storage, "Error al leer el superblock.config");
        exit(EXIT_FAILURE);
    }

    FS_SIZE = config_get_int_value(superblock_config, "FS_SIZE");
    BLOCK_SIZE = config_get_int_value(superblock_config, "BLOCK_SIZE");

    log_info(logger_storage, "Superblock validado correctamente");
    log_info(logger_storage, "FS_SIZE=%d, BLOCK_SIZE=%d", FS_SIZE, BLOCK_SIZE);

    config_destroy(superblock_config);
}
void leer_superblock() {
    char path_superblock[512];
    snprintf(path_superblock, sizeof(path_superblock), "%s/superblock.config", PUNTO_MONTAJE);

    // Si no existe, creamos con valores por defecto
    if(access(path_superblock, F_OK) != 0) {
        log_warning(logger_storage, "No existe superblock.config en %s, creando uno nuevo por defecto...", path_superblock);

        mkdir(PUNTO_MONTAJE, 0777); // crear raíz si no existe

        FILE *superblock = fopen(path_superblock, "w");
        if(superblock == NULL) {
            log_error(logger_storage, "Error al crear superblock.config en %s", path_superblock);
            exit(EXIT_FAILURE);
        }

        fprintf(superblock, "FS_SIZE=4096\n");
        fprintf(superblock, "BLOCK_SIZE=128\n");
        fclose(superblock);

        log_info(logger_storage, "Superblock creado con valores por defecto (FS_SIZE=4096, BLOCK_SIZE=128)");
    }

       t_config *superblock_cfg = config_create(path_superblock);
    if(superblock_cfg == NULL) {
        log_error(logger_storage, "Error al leer el archivo superblock.config");
        exit(EXIT_FAILURE);
    }

    FS_SIZE = config_get_int_value(superblock_cfg, "FS_SIZE");
    BLOCK_SIZE = config_get_int_value(superblock_cfg, "BLOCK_SIZE");

    log_info(logger_storage, "Superblock cargado correctamente: FS_SIZE=%d, BLOCK_SIZE=%d", FS_SIZE, BLOCK_SIZE);
    config_destroy(superblock_cfg);
}