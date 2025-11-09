#include "../include/hash.h"

void crear_tabla_hash() {
    FILE *archivo_tabla_hash = fopen(PATH_BLOCKS_HASH, "wb");
    tabla_hash = config_create(PATH_BLOCKS_HASH);
    if(tabla_hash == NULL) {
        log_error(logger_storage, "Error al crear la tabla hash de bloques en %s", PATH_BLOCKS_HASH);
        abort();
    }
    fclose(archivo_tabla_hash);
}
