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
            if(remove(path) == -1) {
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
    const int query_id_internal = 0;

    if(mkdir(PATH_FILES, 0777) == -1) {
        log_error(logger_storage, "Error creando el espacio logico: %s", strerror(errno));
        abort();
    }

    log_info(logger_storage, "Espacio logico del FS creado correctamente en %s", PATH_FILES);

    // Crear el initial_file:BASE
    if(crear_file(query_id_internal, "initial_file", "BASE") != OK) {
        log_error(logger_storage, "Error creando el initial_file:BASE durante el formateo del FS");
        abort();
    }
    // Truncarlo al tamaño de un bloque
    if(truncar_file(query_id_internal, "initial_file", "BASE", BLOCK_SIZE) != OK) {
        log_error(logger_storage, "Error truncando el initial_file:BASE durante el formateo del FS");
        abort();
    }
}

/*********************************************/
// Validacion del FS existente (FRESH_START = FALSE)
/*********************************************/

void comprobar_fs() {
    leer_superblock();
    cargar_bitmap();
    cargar_tabla_hash();
    restaurar_locks_existentes();
}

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

void restaurar_locks_existentes() {

    DIR *dir_files = opendir(PATH_FILES);
    struct dirent *entry_file;

    if(dir_files == NULL) {
        log_error(logger_storage, "No se pudo abrir el directorio de archivos para restaurar locks: %s", PATH_FILES);
        return;
    }

    // 1. Recorremos los directorios de "FILES"
    while((entry_file = readdir(dir_files)) != NULL) {
        // Ignoramos "." y ".."
        if(strcmp(entry_file->d_name, ".") == 0 || strcmp(entry_file->d_name, "..") == 0) {
            continue;
        }

        // Verificamos que sea un directorio (el FILE es una carpeta)
        if(entry_file->d_type == DT_DIR) {
            char *path_current_file = string_from_format("%s/%s", PATH_FILES, entry_file->d_name);
            DIR *dir_tags = opendir(path_current_file);
            struct dirent *entry_tag;

            if(dir_tags == NULL) {
                log_warning(logger_storage, "No se pudo abrir el subdirectorio: %s", path_current_file);
                free(path_current_file);
                continue;
            }

            // 2. Recorremos los subdirectorios de "TAGS" dentro del FILE
            while((entry_tag = readdir(dir_tags)) != NULL) {
                // Ignoramos "." y ".."
                if(strcmp(entry_tag->d_name, ".") == 0 || strcmp(entry_tag->d_name, "..") == 0) {
                    continue;
                }

                if(entry_tag->d_type == DT_DIR) {
                    // Encontramos un TAG existente. Reconstruimos el Key FILE:TAG
                    char *file_name = entry_file->d_name;
                    char *tag_name = entry_tag->d_name;

                    // Creamos la key para el diccionario
                    char *file_tag_key = string_from_format("%s:%s", file_name, tag_name);

                    // Inicializamos el lock
                    pthread_rwlock_t *lock = malloc(sizeof(pthread_rwlock_t));
                    pthread_rwlock_init(lock, NULL);

                    // Guardamos en el diccionario (Thread Safe por consistencia)
                    pthread_mutex_lock(&mutex_dict_locks_tags);
                    dictionary_put(dict_locks_tags, file_tag_key, lock);
                    pthread_mutex_unlock(&mutex_dict_locks_tags);

                    log_trace(logger_storage, "Lock restaurado para FILE:TAG existente: %s", file_tag_key);

                    free(file_tag_key);
                }
            }
            closedir(dir_tags);
            free(path_current_file);
        }
    }
    closedir(dir_files);
}