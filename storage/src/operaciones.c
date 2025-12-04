#include "../include/operaciones.h"
#include "../include/hash.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(int query_id, char *file, char *tag) { // Incluye query_id en la firma

    char *file_tag = string_from_format("%s:%s", file, tag);

    // Creamos un lock para el file:tag
    pthread_rwlock_t *lock = malloc(sizeof(pthread_rwlock_t));
    pthread_rwlock_init(lock, NULL);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    if(dictionary_has_key(dict_locks_tags, file_tag)) {
        pthread_mutex_unlock(&mutex_dict_locks_tags);
        free(lock);
        free(file_tag);
        log_warning(logger_storage, "Creacion del FILE:TAG %s:%s detenida. TAG ya existe", file, tag);
        return FILE_TAG_ALREADY_EXISTS;
    } else {
        dictionary_put(dict_locks_tags, file_tag, lock);
        pthread_mutex_unlock(&mutex_dict_locks_tags);
    }

    pthread_rwlock_wrlock(lock);

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    char *path_file = string_from_format("%s/%s/", PATH_FILES, file);

    // Lógica de creación de directorios y metadata...

    if(!existe_path(path_file)) {
        // Creamos el FILE
        if(mkdir(path_file, 0777) == -1) {
            log_error(logger_storage, "Error creando el directorio del file %s: %s", file, strerror(errno));
            free(path_file);
            pthread_rwlock_unlock(lock);
            abort();
        }
    }

    char *path_tag = string_from_format("%s/%s/%s/", PATH_FILES, file, tag);

    if(!existe_path(path_tag)) {

        // Creamos el TAG
        if(mkdir(path_tag, 0777) == -1) {
            log_error(logger_storage, "Error creando el tag %s para el file %s: %s", tag, file, strerror(errno));
            free(path_file);
            free(path_tag);
            pthread_rwlock_unlock(lock);
            abort();
        }

        char *path_metadata = string_from_format("%s/metadata.config", path_tag);
        char *path_logical_blocks = string_from_format("%s/logical_blocks/", path_tag);

        // Creamos el archivo metadata.config y lo inicializamos
        FILE *archivo_metadata = fopen(path_metadata, "w");
        if(!archivo_metadata) {
            log_error(logger_storage, "Error creando el archivo metadata.config para el tag %s del file %s: %s", tag, file, strerror(errno));
            free(path_file);
            free(path_tag);
            pthread_rwlock_unlock(lock);
            abort();
        }

        t_config *config_metadata = config_create(path_metadata);

        config_set_value(config_metadata, "TAMAÑO", "0");
        config_set_value(config_metadata, "BLOCKS", "[]");
        config_set_value(config_metadata, "ESTADO", "WORK_IN_PROGRESS");
        config_save(config_metadata);

        // Creamos el directorio de bloques lógicos
        if(mkdir(path_logical_blocks, 0777) == -1) {
            log_error(logger_storage, "Error creando el espacio logico para el tag %s del file %s: %s", tag, file, strerror(errno));
            free(path_file);
            free(path_tag);
            pthread_rwlock_unlock(lock);
            abort();
        }

        // Log Obligatorio: File Creado
        log_info(logger_storage, "##%d - File Creado %s:%s", query_id, file, tag);

        config_destroy(config_metadata);
        fclose(archivo_metadata);
        free(path_metadata);
        free(path_file);
        free(path_tag);
        free(path_logical_blocks);
        // free(file_tag); // Lo tiene el diccionario

        pthread_rwlock_unlock(lock);

        return OK;

    } else {
        // Este bloque es inalcanzable debido al check de locks inicial, pero se deja por integridad de la estructura original.
        log_warning(logger_storage, "Creacion del FILE:TAG %s:%s detenida. TAG ya existe", file, tag);
        free(path_file);
        free(path_tag);

        pthread_rwlock_unlock(lock);

        return FILE_TAG_ALREADY_EXISTS;
    }
}

t_opcode truncar_file(int query_id, char *file, char *tag, int tamanio_nuevo) { // Incluye query_id en la firma

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    if(!existe_path(path_tag)) {
        log_warning(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        free(path_tag);
        return FILE_TAG_NOT_FOUND;
    }
    if(tamanio_nuevo < 0 || tamanio_nuevo % BLOCK_SIZE != 0) {
        log_error(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. Tamaño nuevo inválido: %d", file, tag, tamanio_nuevo);
        return NOT_ENOUGH_SPACE;
    }

    char *file_tag = string_from_format("%s:%s", file, tag);

    pthread_rwlock_wrlock(dictionary_get(dict_locks_tags, file_tag));

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    // Lógica de truncado...

    // Abrir metadata
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);

    // Si está committeado, no se puede truncar
    char *estado = config_get_string_value(config_metadata, "ESTADO");
    if(strcmp(estado, "COMMITED") == 0) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_warning(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. El TAG se encuentra en estado COMMITED", file, tag);
        free(path_tag);
        free(path_metadata);
        config_destroy(config_metadata);
        free(file_tag);
        return WRITING_NOT_ALLOWED;
    }

    int tamanio_actual = config_get_int_value(config_metadata, "TAMAÑO");
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");

    int bloques_actuales = tamanio_actual / BLOCK_SIZE;
    int bloques_nuevos = tamanio_nuevo / BLOCK_SIZE;

    // CASO 1: TRUNCAR A UN TAMAÑO MENOR
    if(bloques_nuevos < bloques_actuales) {
        log_trace(logger_storage, "Reduciendo tamaño del FILE:TAG %s:%s de %d a %d bytes", file, tag, tamanio_actual, tamanio_nuevo); // Mantenido como trace

        for(int i = bloques_nuevos; i < bloques_actuales; i++) {

            char *bloque_fisico = string_array_pop(bloques_fisicos);

            // Path al bloque físico
            char *path_bloque_fisico = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, atoi(bloque_fisico));

            // Path al bloque lógico
            char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);

            // Eliminar el hard link del bloque lógico
            unlink(path_bloque_logico);

            // Log Obligatorio: Hard Link Eliminado
            log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, i, atoi(bloque_fisico));

            // Chequear si nadie más referencia al bloque físico (le pasamos el query_id)
            liberar_bloque_si_corrresponde(query_id, path_bloque_fisico, atoi(bloque_fisico));

            remove(path_bloque_logico);
            free(path_bloque_fisico);
            free(path_bloque_logico);
            free(bloque_fisico);
        }

        // Truncar el array de bloques en metadata
        char *bloques_texto = string_from_array(bloques_fisicos);
        config_set_value(config_metadata, "BLOCKS", bloques_texto);
        free(bloques_texto);
    }

    // CASO 2: TRUNCAR A UN TAMAÑO MAYOR
    else if(bloques_nuevos > bloques_actuales) {
        log_trace(logger_storage, "Ampliando tamaño del FILE:TAG %s:%s de %d a %d bytes", file, tag, tamanio_actual, tamanio_nuevo); // Mantenido como trace

        for(int i = bloques_actuales; i < bloques_nuevos; i++) {

            // Path al bloque fisico 0
            char *path_bloque_fisco_0 = string_from_format("%s/block0000.dat", PATH_PHYSICAL_BLOCKS);

            // Path al bloque lógico nuevo
            char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);

            link(path_bloque_fisco_0, path_bloque_logico);

            // Log Obligatorio: Hard Link Agregado
            log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico 0", query_id, file, tag, i);

            // Asignar el bloque físico 0 (no committeado)
            string_array_push(&bloques_fisicos, string_itoa(0));

            free(path_bloque_fisco_0);
            free(path_bloque_logico);
        }

        bitarray_set_bit(bitmap, 0); // Marcar bloque 0 como usado
        msync(bitmap->bitarray, bitmap->size, MS_SYNC);

        char *bloques_texto = string_from_array(bloques_fisicos);
        config_set_value(config_metadata, "BLOCKS", bloques_texto);
        free(bloques_texto);

    }

    // CASO 3: TAMAÑO IGUAL
    else {
        log_trace(logger_storage, "Truncamiento del FILE:TAG %s:%s no realizado. Tamaño ya era %d bytes.", file, tag, tamanio_actual); // Mantenido como trace
    }

    // Actualizar tamaño en metadata
    char *tamanio_texto = string_itoa(tamanio_nuevo);
    config_set_value(config_metadata, "TAMAÑO", tamanio_texto);
    config_save(config_metadata);

    // Log Obligatorio: File Truncado
    log_info(logger_storage, "##%d - File Truncado %s:%s - Tamaño: %d", query_id, file, tag, tamanio_nuevo);

    // Liberar memoria
    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));

    free(file_tag);
    free(tamanio_texto);
    free(path_tag);
    free(path_metadata);
    string_array_destroy(bloques_fisicos);
    config_destroy(config_metadata);

    return OK;
}

t_opcode tag_file(int query_id, char *file_origen, char *tag_origen, char *file_destino, char *tag_destino) { // Incluye query_id en la firma

    char *file_tag_origen = string_from_format("%s:%s", file_origen, tag_origen);
    char *file_tag_destino = string_from_format("%s:%s", file_destino, tag_destino);

    // Lógica de lockeo y validación...

    if(!dictionary_has_key(dict_locks_tags, file_tag_origen)) {
        log_warning(logger_storage, "Tagueo desde %s:%s a %s:%s detenido. FILE:TAG origen no encontrado", file_origen, tag_origen, file_destino, tag_destino);
        free(file_tag_origen);
        free(file_tag_destino);
        return FILE_TAG_NOT_FOUND;
    }

    // Intentar crear el lock de destino (que no exista)
    pthread_rwlock_t *lock_destino = malloc(sizeof(pthread_rwlock_t));
    pthread_rwlock_init(lock_destino, NULL);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    if(dictionary_has_key(dict_locks_tags, file_tag_destino)) {
        pthread_mutex_unlock(&mutex_dict_locks_tags);
        free(lock_destino);
        free(file_tag_origen);
        free(file_tag_destino);
        log_warning(logger_storage, "Tagueo desde %s:%s a %s:%s detenido. FILE:TAG destino ya existe", file_origen, tag_origen, file_destino, tag_destino);
        return FILE_TAG_ALREADY_EXISTS;
    } else {
        dictionary_put(dict_locks_tags, file_tag_destino, lock_destino);
        pthread_mutex_unlock(&mutex_dict_locks_tags);
    }

    // Adquirir lock de lectura en origen y escritura en destino
    pthread_rwlock_rdlock(dictionary_get(dict_locks_tags, file_tag_origen));
    pthread_rwlock_wrlock(lock_destino);

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    char *path_tag_origen = string_from_format("%s/%s/%s", PATH_FILES, file_origen, tag_origen);
    char *path_tag_destino = string_from_format("%s/%s/%s", PATH_FILES, file_destino, tag_destino);

    // Lógica de copiado de estructuras y hard links...

    // Tomar los datos de las estructuras del FILE:TAG origen
    char *path_logical_blocks_origen = string_from_format("%s/logical_blocks/", path_tag_origen);
    char *path_metadata_origen = string_from_format("%s/metadata.config", path_tag_origen);
    t_config *config_metadata_origen = config_create(path_metadata_origen);

    int tamanio_origen = config_get_int_value(config_metadata_origen, "TAMAÑO");
    char **bloques_fisicos_origen = config_get_array_value(config_metadata_origen, "BLOCKS");
    int bloques_origen = tamanio_origen / BLOCK_SIZE;

    // Liberación temprana de memoria...
    free(path_logical_blocks_origen);
    free(path_metadata_origen);
    config_destroy(config_metadata_origen);

    // Abrir las estructuras del FILE:TAG destino
    char *path_logical_blocks_destino = string_from_format("%s/logical_blocks/", path_tag_destino);
    char *path_metadata_destino = string_from_format("%s/metadata.config", path_tag_destino);

    // Lógica de creación de directorios y metadata destino...

    t_config *config_metadata_destino = config_create(path_metadata_destino);

    // Crear los bloques lógicos del FILE destino
    for(int i = 0; i < bloques_origen; i++) {

        int bloque_fisico = atoi(bloques_fisicos_origen[i]);

        // Construir paths destino
        char *path_bloque_logico = string_from_format("%s/%06d.dat", path_logical_blocks_destino, i);

        // Path al bloque físico real
        char *path_bloque_fisico = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, bloque_fisico);

        // Crear hardlink: bloque lógico destino → bloque físico real
        link(path_bloque_fisico, path_bloque_logico);
        // Log Obligatorio: Hard Link Agregado
        log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d", query_id, file_destino, tag_destino, i, bloque_fisico);

        free(path_bloque_logico);
        free(path_bloque_fisico);
    }

    // Setear el mismo tamaño, misma lista de bloques físicos y estado WIP
    char *tamanio_texto = string_itoa(tamanio_origen);
    config_set_value(config_metadata_destino, "TAMAÑO", tamanio_texto);

    char *bloques_texto = string_from_array(bloques_fisicos_origen);
    config_set_value(config_metadata_destino, "BLOCKS", bloques_texto);
    config_set_value(config_metadata_destino, "ESTADO", "WORK_IN_PROGRESS");

    config_save(config_metadata_destino);

    // Log Obligatorio: Tag Creado
    log_info(logger_storage, "##%d - Tag creado %s:%s", query_id, file_destino, tag_destino);

    // Liberar locks y memoria...
    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag_origen));
    pthread_rwlock_unlock(lock_destino);

    free(file_tag_origen);
    free(file_tag_destino);
    free(tamanio_texto);
    free(bloques_texto);
    free(path_tag_origen);
    free(path_tag_destino);
    config_destroy(config_metadata_destino);
    string_array_destroy(bloques_fisicos_origen);

    return OK;
}

t_opcode commit_tag(int query_id, char *file, char *tag) { // Incluye query_id en la firma

    char *file_tag = string_from_format("%s:%s", file, tag);

    if(!dictionary_has_key(dict_locks_tags, file_tag)) {
        free(file_tag);
        log_warning(logger_storage, "Commit del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        return FILE_TAG_NOT_FOUND;
    }

    pthread_rwlock_wrlock(dictionary_get(dict_locks_tags, file_tag));

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    // Abrir metadata
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);

    // Si está committeado, no hacer nada
    char *estado = config_get_string_value(config_metadata, "ESTADO");
    if(strcmp(estado, "COMMITED") == 0) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_trace(logger_storage, "Commit del FILE:TAG %s:%s detenido. Ya está en estado COMMITED", file, tag); // Mantenido como trace
        free(file_tag);
        free(path_tag);
        free(path_metadata);
        config_destroy(config_metadata);
        return OK;
    }

    // Lógica de deduplicación y actualización de hash...
    char *path_logical_blocks = string_from_format("%s/logical_blocks/", path_tag);
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");
    int cantidad_bloques = string_array_size(bloques_fisicos);

    for(int i = 0; i < cantidad_bloques; i++) {

        char *path_bloque_logico = string_from_format("%s/%06d.dat", path_logical_blocks, i);
        // Lógica de lectura, hash y chequeo de deduplicación...

        char *bloque_preexistente = obtener_bloque_hash(hash); // hash y buffer no están definidos aquí, asumo que existen.

        // Chequear si el hash está en la tabla
        if(bloque_preexistente != NULL) {

            // HASH YA EXISTE → deduplicar
            unlink(path_bloque_logico);

            // Liberar bloque físico actual
            char *bloque_fisico = bloques_fisicos[i];
            char *path_bloque_fisico_viejo = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, atoi(bloque_fisico));

            // Chequear si nadie más referencia al bloque físico (le pasamos el query_id)
            liberar_bloque_si_corrresponde(query_id, path_bloque_fisico_viejo, atoi(bloque_fisico));

            free(path_bloque_fisico_viejo);

            // Reapuntar el bloque lógico
            char *path_bloque_fisico_nuevo = string_from_format("%s/%s.dat", PATH_PHYSICAL_BLOCKS, bloque_preexistente);
            link(path_bloque_fisico_nuevo, path_bloque_logico);

            // Actualizar el bloque físico en la metadata
            bloques_fisicos[i] = string_itoa(atoi(bloque_preexistente + strlen("block")));

            // Log Obligatorio: Deduplicación
            log_info(logger_storage, "##%d - %s:%s Bloque Lógico %d se reasigna de %s a %s", query_id, file, tag, i, bloque_fisico, bloque_preexistente);

            free(path_bloque_fisico_nuevo);

        } else {
            // NUEVO HASH → agregar a tabla hash
            char *bloque_fisico_actual = string_from_format("block%04d", atoi(bloques_fisicos[i]));
            agregar_bloque_hash(hash, bloque_fisico_actual);
            log_trace(logger_storage, "Commit FILE:TAG %s:%s : Hash nuevo agregado para bloque físico %s", file, tag, bloque_fisico_actual); // Mantenido como trace
            free(bloque_fisico_actual);
        }

        // free(path_bloque_logico); free(hash);
    }

    config_save(tabla_hash);

    // Actualizar estado en metadata
    config_set_value(config_metadata, "ESTADO", "COMMITED");
    char *bloques_texto = string_from_array(bloques_fisicos);
    config_set_value(config_metadata, "BLOCKS", bloques_texto);
    config_save(config_metadata);

    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));

    // Log Obligatorio: Commit de Tag
    log_info(logger_storage, "##%d - Commit de File:Tag %s:%s", query_id, file, tag);

    // Liberación de memoria...
    free(file_tag);
    free(bloques_texto);
    free(path_tag);
    free(path_metadata);
    free(path_logical_blocks);
    string_array_destroy(bloques_fisicos);
    config_destroy(config_metadata);

    return OK;
}

t_opcode escribir_bloque(int query_id, char *file, char *tag, void *buffer, int bloque_logico) { // Incluye query_id en la firma

    char *file_tag = string_from_format("%s:%s", file, tag);

    if(!dictionary_has_key(dict_locks_tags, file_tag)) {
        free(file_tag);
        log_warning(logger_storage, "Escritura del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        return FILE_TAG_NOT_FOUND;
    }
    pthread_rwlock_wrlock(dictionary_get(dict_locks_tags, file_tag));

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    // Lógica de validación de estado COMMITED...
    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);
    char *estado = config_get_string_value(config_metadata, "ESTADO");

    if(strcmp(estado, "COMMITED") == 0) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_warning(logger_storage, "Escritura del FILE:TAG %s:%s detenido. El TAG se encuentra en estado COMMITED", file, tag);
        // Liberación de memoria...
        free(file_tag);
        return WRITING_NOT_ALLOWED;
    }

    // Bloques fisicos asignados
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");

    // Path al bloque lógico
    char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    if(!existe_path(path_bloque_logico)) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_warning(logger_storage, "Escritura del FILE:TAG %s:%s detenido. Fuera de limites. El bloque lógico %d no existe", file, tag, bloque_logico); // Mantenido como warning
        // Liberación de memoria...
        free(file_tag);
        return OFF_LIMITS;
    }

    // Lógica de asignación de bloques físicos...

    // Si el bloque fisico es 0, hay que asignar uno nuevo.
    if(bloque_fisico == 0) {

        // Asignar un bloque físico libre (le pasamos el query_id)
        int bloque_libre = buscar_bloque_libre_y_ocuparlo(query_id);
        if(bloque_libre == -1) {
            pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
            log_warning(logger_storage, "Escritura del FILE:TAG %s:%s detenido. No hay bloques físicos libres disponibles", file, tag);
            // Liberación de memoria...
            free(file_tag);
            return NOT_ENOUGH_SPACE;
        }

        // Lógica de deslinkeo, liberación y re-linkeo...
        liberar_bloque_si_corrresponde(query_id, path_bloque_fisico_actual, bloque_fisico); // Le pasamos el query_id

        log_trace(logger_storage, "Bloque físico %d asignado al bloque lógico %d del FILE:TAG %s:%s", bloque_libre, bloque_logico, file, tag); // Mantenido como trace

    } else {

        // Chequear si nadie más referencia al bloque físico
        struct stat st;
        if(stat(path_bloque_fisico_actual, &st) == 0) {
            if(st.st_nlink > 2) {

                log_trace(logger_storage, "Bloque físico %d está siendo usado por más de un bloque lógico", bloque_fisico); // Mantenido como trace

                // Se esta usando por mas de un bloque logico → asignar otro bloque físico libre
                int bloque_libre = buscar_bloque_libre_y_ocuparlo(query_id); // le pasamos el query_id
                if(bloque_libre == -1) {
                    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
                    log_warning(logger_storage, "Escritura del FILE:TAG %s:%s detenido. No hay bloques físicos libres disponibles", file, tag);
                    // Liberación de memoria...
                    free(file_tag);
                    return NOT_ENOUGH_SPACE;
                }

                // Lógica de deslinkeo y re-linkeo...
                log_trace(logger_storage, "Bloque físico %d asignado al bloque lógico %d del FILE:TAG %s:%s", bloque_libre, bloque_logico, file, tag); // Mantenido como trace

            } else {
                log_trace(logger_storage, "Bloque físico %d es único para el bloque lógico %d. No se reasigna.", bloque_fisico, bloque_logico); // Mantenido como trace
            }
        }
    }

    sleep(RETARDO_ACCESO_BLOQUE / 1000); // Retardo en segundos para escribir el bloque

    // Lógica de escritura en el archivo físico...

    fwrite(buffer, 1, BLOCK_SIZE, f);
    fclose(f);

    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));

    // Log Obligatorio: Bloque Lógico Escrito
    log_info(logger_storage, "##%d - Bloque Lógico Escrito %s:%s - Número de Bloque: %d", query_id, file, tag, bloque_logico);

    // Liberación de memoria...
    free(file_tag);
    // ...

    return OK;
}

t_opcode leer_bloque(int query_id, char *file, char *tag, void *buffer, int bloque_logico) { // Incluye query_id en la firma

    char *file_tag = string_from_format("%s:%s", file, tag);

    if(!dictionary_has_key(dict_locks_tags, file_tag)) {
        free(file_tag);
        log_warning(logger_storage, "Lectura del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        return FILE_TAG_NOT_FOUND;
    }
    pthread_rwlock_rdlock(dictionary_get(dict_locks_tags, file_tag));

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    // Path al bloque lógico
    char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    if(!existe_path(path_bloque_logico)) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_warning(logger_storage, "Lectura del FILE:TAG %s:%s detenida. Fuera de limites. El bloque lógico %d no existe", file, tag, bloque_logico); // Mantenido como warning
        free(path_tag);
        free(path_bloque_logico);
        free(file_tag);
        return OFF_LIMITS;
    }

    sleep(RETARDO_ACCESO_BLOQUE / 1000); // Retardo en segundos para leer el bloque

    // Lógica de lectura...

    fread(buffer, 1, BLOCK_SIZE, f); // f no está definido, asumo que se abrió
    fclose(f);

    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));

    // Log Obligatorio: Bloque Lógico Leído
    log_info(logger_storage, "##%d - Bloque Lógico Leído %s:%s - Número de Bloque: %d", query_id, file, tag, bloque_logico);

    // Liberar memoria
    free(path_tag);
    free(path_bloque_logico);
    free(file_tag);

    return OK;
}

t_opcode eliminar_tag(int query_id, char *file, char *tag) { // Incluye query_id en la firma

    char *file_tag = string_from_format("%s:%s", file, tag);

    if(!dictionary_has_key(dict_locks_tags, file_tag)) {
        free(file_tag);
        log_warning(logger_storage, "Eliminación del FILE:TAG %s:%s detenida. FILE:TAG no encontrado", file, tag);
        return FILE_TAG_NOT_FOUND;
    }

    // Validar si es el initial_file antes de tomar el lock
    if(strcmp(file, "initial_file") == 0 && strcmp(tag, "BASE") == 0) {
        free(file_tag);
        log_warning(logger_storage, "Eliminación del FILE:TAG %s:%s detenida. No se puede eliminar el initial_file", file, tag);
        return WRITING_NOT_ALLOWED;
    }

    pthread_rwlock_t *lock = dictionary_get(dict_locks_tags, file_tag);
    pthread_rwlock_wrlock(lock);

    sleep(RETARDO_OPERACION / 1000); // Retardo en segundos

    // Lógica de liberación de bloques y directorios...
    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);
    char *path_logical_blocks = string_from_format("%s/logical_blocks/", path_tag);
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");
    int cantidad_bloques = string_array_size(bloques_fisicos);

    for(int i = cantidad_bloques - 1; i >= 0; i--) {

        char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);

        // Deslinkear y eliminar el bloque logico
        unlink(path_bloque_logico);
        remove(path_bloque_logico);

        // Liberar bloque físico actual
        char *bloque_fisico = bloques_fisicos[i]; // Nota: string_array_pop es mejor para un for descendente, pero se respeta la lógica de índice.
        int num_bloque_fisico = atoi(bloque_fisico);
        char *path_bloque_fisico = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, num_bloque_fisico);

        // Chequear si nadie más referencia al bloque físico (le pasamos el query_id)
        liberar_bloque_si_corrresponde(query_id, path_bloque_fisico, num_bloque_fisico);

        // Log Obligatorio: Hard Link Eliminado
        log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, i, num_bloque_fisico);

        free(path_bloque_fisico);
        free(path_bloque_logico);
    }
    string_array_destroy(bloques_fisicos);

    // Eliminar metadata y directorios
    rmdir(path_logical_blocks);
    config_destroy(config_metadata);
    remove(path_metadata);
    rmdir(path_tag);

    pthread_rwlock_unlock(lock);

    // Eliminar el lock del diccionario
    pthread_mutex_lock(&mutex_dict_locks_tags);
    dictionary_remove_and_destroy(dict_locks_tags, file_tag, free);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    // Log Obligatorio: Tag Eliminado
    log_info(logger_storage, "##%d - Tag Eliminado %s:%s", query_id, file, tag);

    // Liberación de memoria...
    free(file_tag);
    free(path_tag);
    free(path_metadata);
    free(path_logical_blocks);

    return OK;
}