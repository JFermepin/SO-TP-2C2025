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
        log_warning(logger_storage, "No existe blocks_hash_index.config, creando uno vacío");
        abort();
    }

    tabla_hash = config_create(PATH_BLOCKS_HASH);
    if(!tabla_hash) {
        log_error(logger_storage, "No se pudo leer tabla hash existente");
        exit(EXIT_FAILURE);
    }

    log_info(logger_storage, "Tabla hash cargada correctamente.");
}
