#include "../include/operaciones.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(char *nombre, char *tag) {

    char *path_file = string_from_format("%s/%s/", PATH_FILES, nombre);

    // Verificamos si el file ya existe (Es necesario chequear que el FILE existe??? Solo se usa crear_file para files de 0 y TAG para hacer tags nuevos? O se puede usar crear_file para crear un TAG dentro de un file preexistente?
    if(!existe_directorio(path_file)) {

        // Creamos el FILE
        if(mkdir(path_file, 0777) == -1) {
            log_error(logger_storage, "Error creando el directorio del file %s: %s", nombre, strerror(errno));
            free(path_file);
            abort();
        }

        char *path_tag = string_from_format("%s/%s/%s/", PATH_FILES, nombre, tag);

        // Verificamos si ya existe el TAG
        if(!existe_directorio(path_tag)) {

            // Creamos el TAG
            if(mkdir(path_tag, 0777) == -1) {
                log_error(logger_storage, "Error creando el tag %s para el file %s: %s", tag, nombre, strerror(errno));
                free(path_file);
                free(path_tag);
                abort();
            }

            char *path_metadata = string_from_format("%s/metadata.config", path_tag);

            // Creamos el archivo metadata.config y lo inicializamos
            FILE *archivo_metadata = fopen(path_metadata, "w");
            if(!archivo_metadata) {
                log_error(logger_storage, "Error creando el archivo metadata.config para el tag %s del file %s: %s", tag, nombre, strerror(errno));
                free(path_file);
                free(path_tag);
                abort();
            }

            t_config *config_metadata = config_create(path_metadata);

            config_set_value(config_metadata, "TAMAÑO", "0");
            config_set_value(config_metadata, "BLOCKS", "[]");
            config_set_value(config_metadata, "ESTADO", "WORK_IN_PROGRESS");
            config_save(config_metadata);

            log_info(logger_storage, "FILE:TAG %s:%s creado correctamente", nombre, tag);

            config_destroy(config_metadata);
            fclose(archivo_metadata);
            free(path_metadata);
            free(path_file);
            free(path_tag);

            return OK;

        } else {
            log_warning(logger_storage, "Creacion del FILE:TAG %s:%s detenida. TAG ya existe", nombre, tag);
            free(path_file);
            free(path_tag);
            return FILE_TAG_ALREADY_EXISTS;
        }

    } else {
        // Si existe el FILE, devolvemos error
        log_warning(logger_storage, "Creacion del FILE:TAG %s:%s detenida. FILE ya existe", nombre, tag);
        free(path_file);
        return FILE_TAG_ALREADY_EXISTS;
    }
}

// t_opcode truncar_file(char *nombre, char *tag, int tamanio_nuevo) {
//     char *path_tag = string_from_format("%s/%s/%s/", PATH_FILES, nombre, tag);
//     if(existe_directorio(path_tag)) {
//         formatear_directorio(path_tag, NULL);
//         log_info(logger_storage, "FILE:TAG %s:%s truncado correctamente", nombre, tag);
//         free(path_tag);
//         return OK;
//     } else {
//         log_warning(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", nombre, tag);
//         free(path_tag);
//         return FILE_TAG_NOT_FOUND;
//     }
// }

/*********************************************/
// Funciones auxiliares
/*********************************************/

bool existe_directorio(char *path) {
    struct stat st;
    bool existe = (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
    return existe;
}

bool existe_archivo(char *path) {
    struct stat st;
    bool existe = (stat(path, &st) == 0 && S_ISREG(st.st_mode));
    return existe;
}