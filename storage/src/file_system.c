#include "../include/file_system.h"
#include "../include/bitmap.h"
#include "../include/hash.h"
#include "../include/operaciones.h"

/*********************************************/
// Formateo del FS (FRESH_START = TRUE)
/*********************************************/

void formatear_fs() {
    leer_superblock();                                        // Leo el superblock para saber FS_SIZE y BLOCK_SIZE
    formatear_directorio(PUNTO_MONTAJE, "superblock.config"); // Formateo todo el FS excepto el superblock
    crear_espacio_fisico();                                   // Creamos el espacio fisico del FS
    crear_bitmap();                                           // Creamos el bitmap
    crear_tabla_hash();                                       // Creamos la tabla hash de archivos
    crear_espacio_logico();                                   // Creamos el espacio logico de archivos
}

void formatear_directorio(char *path_base, char *excepcion) {

    // Limpiar el path base, excepto un archivo o directorio
    DIR *directorio = opendir(path_base);
    if(!directorio) {
        log_error(logger_storage, "No se pudo abrir el directorio para formatearlo");
        abort();
    }

    struct dirent *entrada;
    struct stat st;

    while((entrada = readdir(directorio)) != NULL) {

        // Ignorar .(mismo directorio) y ..(directorio padre)
        if(strcmp(entrada->d_name, ".") == 0 || strcmp(entrada->d_name, "..") == 0)
            continue;

        // Ignorar el archivo que no queremos borrar (para el caso del FS, el superblock.config)
        if(excepcion != NULL && strcmp(entrada->d_name, excepcion) == 0)
            continue;

        // Ruta completa
        char *path = string_from_format("%s/%s", path_base, entrada->d_name);

        // Obtener estado (atributos como tipo (archivo o carpeta), tamaño, permisos, etc.)
        if(stat(path, &st) == -1) {
            log_warning(logger_storage, "No se pudo obtener el estado de %s para eliminarlo: %s", path, strerror(errno));
            abort();
        }

        // Si es un directorio, eliminar su contenido recursivamente
        if(S_ISDIR(st.st_mode)) {
            string_append(&path, "/");
            formatear_directorio(path, NULL);
            if(rmdir(path) == -1) {
                log_error(logger_storage, "Error eliminando directorio %s: %s", path, strerror(errno));
                abort();
            }
        } else {
            if(unlink(path) == -1) {
                log_error(logger_storage, "Error eliminando archivo %s: %s", path, strerror(errno));
                abort();
            }
        }

        free(path);
    }

    closedir(directorio);
}

void crear_espacio_fisico() {

    mkdir(PATH_PHYSICAL_BLOCKS, 0777);
    char *contenido_vacio = string_repeat('0', BLOCK_SIZE); // Relleno del bloque con ceros

    for(int i = 0; i < BLOCK_COUNT; i++) {
        char *path_bloque_fisico = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, i);

        FILE *bloque_fisico = fopen(path_bloque_fisico, "wb");
        if(!bloque_fisico) {
            log_error(logger_storage, "Error abriendo el bloque fisico %d en %s", i, path_bloque_fisico);
            free(contenido_vacio);
            free(path_bloque_fisico);
            exit(EXIT_FAILURE);
        }

        size_t escritos = fwrite(contenido_vacio, sizeof(char), BLOCK_SIZE, bloque_fisico);
        if(escritos != BLOCK_SIZE) {
            log_error(logger_storage, "Error escribiendo en el bloque fisico %d en %s", i, path_bloque_fisico);
            fclose(bloque_fisico);
            free(contenido_vacio);
            free(path_bloque_fisico);
            exit(EXIT_FAILURE);
        }

        fclose(bloque_fisico);
        free(path_bloque_fisico);
    }

    free(contenido_vacio);
    log_info(logger_storage, "Espacio fisico del FS creado correctamente: %d bloques de %d bytes", BLOCK_COUNT, BLOCK_SIZE);
}

void crear_espacio_logico() {

    if(mkdir(PATH_FILES, 0777) == -1) {
        log_error(logger_storage, "Error creando el espacio logico: %s", strerror(errno));
        abort();
    }

    log_info(logger_storage, "Espacio logico del FS creado correctamente en %s", PATH_FILES);

    // Crear el initial_file:BASE
    if(crear_file("initial_file", "BASE") != OK) {
        log_error(logger_storage, "Error creando el initial_file:BASE durante el formateo del FS");
        abort();
    }
    // Truncarlo al tamaño de un bloque
    if(truncar_file("initial_file", "BASE", BLOCK_SIZE * 4) != OK) {
        log_error(logger_storage, "Error truncando el initial_file:BASE durante el formateo del FS");
        abort();
    }

    tag_file("initial_file", "BASE", "initial_file", "BASE_2"); // Crear el tag BASE_2 para el initial_file
}

/*********************************************/
// Validacion del FS existente (FRESH_START = FALSE)
/*********************************************/

// void validar_fs(){
//     leer_superblock();
//     validar_bitmap();
//     validar_tabla_hash(); //No se si es necesario
//     validar_files(); //No se si es necesario
// } // TODO

void leer_superblock() {

    char *path_superblock = string_from_format("%s/superblock.config", PUNTO_MONTAJE);

    t_config *config_superblock = config_create(path_superblock);
    if(config_superblock == NULL) {
        log_error(logger_storage, "Error al leer el archivo superblock.config. No se encontró o no existe.");
        exit(EXIT_FAILURE);
    }

    FS_SIZE = config_get_int_value(config_superblock, "FS_SIZE");
    BLOCK_SIZE = config_get_int_value(config_superblock, "BLOCK_SIZE");
    BLOCK_COUNT = FS_SIZE / BLOCK_SIZE; // SIEMPRE el block size es un divisor de FS SIZE

    log_info(logger_storage, "Superblock cargado correctamente: FS_SIZE = %d, BLOCK_SIZE = %d, BLOCK_COUNT = %d", FS_SIZE, BLOCK_SIZE, BLOCK_COUNT);

    config_destroy(config_superblock);
    free(path_superblock);
}