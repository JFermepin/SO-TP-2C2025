#include "../include/hash.h"
#include "../include/operaciones.h"

void crear_tabla_hash() {
    FILE *archivo_tabla_hash = fopen(PATH_BLOCKS_HASH, "wb");
    tabla_hash = config_create(PATH_BLOCKS_HASH);
    if(tabla_hash == NULL) {
        log_error(logger_storage, "Error al crear la tabla hash de bloques en %s", PATH_BLOCKS_HASH);
        abort();
    }
    fclose(archivo_tabla_hash);
}

void cargar_tabla_hash() {

    if(!existe_path(PATH_BLOCKS_HASH)) {
        log_warning(logger_storage, "No existe blocks_hash_index.config");
        abort();
    }

    tabla_hash = config_create(PATH_BLOCKS_HASH);
    if(!tabla_hash) {
        log_error(logger_storage, "No se pudo leer tabla hash existente");
        exit(EXIT_FAILURE);
    }

    log_info(logger_storage, "Tabla hash cargada correctamente.");
}

char *obtener_bloque_hash(char *hash) {
    pthread_rwlock_rdlock(&lock_tabla_hash);
    if(config_has_property(tabla_hash, hash)) {
        log_info(logger_storage, "El hash %s existe en la tabla hash.", hash);
        char *bloque = config_get_string_value(tabla_hash, hash);
        pthread_rwlock_unlock(&lock_tabla_hash);
        return bloque;
    } else {
        log_info(logger_storage, "El hash %s no existe en la tabla hash.", hash);
        pthread_rwlock_unlock(&lock_tabla_hash);
        return NULL;
    }
}

void agregar_bloque_hash(char *hash, char *bloque_fisico) {
    pthread_rwlock_wrlock(&lock_tabla_hash);

    config_set_value(tabla_hash, hash, bloque_fisico);
    config_save(tabla_hash);
    log_info(logger_storage, "El hash %s agregado a la tabla hash con bloque físico %s.", hash, bloque_fisico);

    pthread_rwlock_unlock(&lock_tabla_hash);
}

void eliminar_bloque_hash(char *hash) {
    pthread_rwlock_wrlock(&lock_tabla_hash);

    if(config_has_property(tabla_hash, hash)) {
        config_remove_key(tabla_hash, hash);
        config_save(tabla_hash);
        log_info(logger_storage, "El hash %s eliminado de la tabla hash.", hash);
    } else {
        log_info(logger_storage, "El hash %s no existe en la tabla hash. No se puede eliminar.", hash);
    }

    pthread_rwlock_unlock(&lock_tabla_hash);
}