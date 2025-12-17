#include "../include/operaciones.h"
#include "../include/bitmap.h"
#include "../include/hash.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(int query_id, char *file, char *tag) {

    char *file_tag = string_from_format("%s:%s", file, tag);

    // Creamos un lock para el file:tag
    pthread_rwlock_t *lock = malloc(sizeof(pthread_rwlock_t));
    pthread_rwlock_init(lock, NULL);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    if(dictionary_has_key(dict_locks_tags, file_tag)) {
        pthread_mutex_unlock(&mutex_dict_locks_tags);
        free(lock);
        free(file_tag);
        log_error(logger_storage, "Creacion del FILE:TAG %s:%s detenida. TAG ya existe", file, tag);
        return FILE_TAG_ALREADY_EXISTS;
    } else {
        dictionary_put(dict_locks_tags, file_tag, lock);
        pthread_mutex_unlock(&mutex_dict_locks_tags);
    }

    pthread_rwlock_wrlock(lock);

    usleep(RETARDO_OPERACION * 1000); // Retardo en segundos

    char *path_file = string_from_format("%s/%s", PATH_FILES, file);

    // Verificamos si el file ya existe (Es necesario chequear que el FILE existe??? Solo se usa crear_file para files de 0 y TAG para hacer tags nuevos? O se puede usar crear_file para crear un TAG dentro de un file preexistente?
    if(!existe_path(path_file)) {
        // Creamos el FILE
        if(mkdir(path_file, 0777) == -1) {
            log_error(logger_storage, "Error creando el directorio del file %s: %s", file, strerror(errno));
            free(path_file);
            abort();
        }
    }

    char *path_tag = string_from_format("%s/%s", path_file, tag);

    // Verificamos si ya existe el TAG
    if(!existe_path(path_tag)) {

        // Creamos el TAG
        if(mkdir(path_tag, 0777) == -1) {
            log_error(logger_storage, "Error creando el tag %s para el file %s: %s", tag, file, strerror(errno));
            free(path_file);
            free(path_tag);
            abort();
        }

        char *path_metadata = string_from_format("%s/metadata.config", path_tag);
        char *path_logical_blocks = string_from_format("%s/logical_blocks", path_tag);

        // Creamos el archivo metadata.config y lo inicializamos
        FILE *archivo_metadata = fopen(path_metadata, "w");
        if(!archivo_metadata) {
            log_error(logger_storage, "Error creando el archivo metadata.cnfig para el tag %s del file %s: %s", tag, file, strerror(errno));
            free(path_file);
            free(path_tag);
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
            abort();
        }

        log_info(logger_storage, "##%d - File Creado %s:%s", query_id, file, tag);

        config_destroy(config_metadata);
        fclose(archivo_metadata);
        free(path_metadata);
        free(path_file);
        free(path_tag);
        free(path_logical_blocks);
        free(file_tag);

        pthread_rwlock_unlock(lock);

        return OK;

    } else {

        log_error(logger_storage, "Creacion del FILE:TAG %s:%s detenida. TAG ya existe", file, tag);

        free(path_file);
        free(path_tag);

        pthread_rwlock_unlock(lock);

        return FILE_TAG_ALREADY_EXISTS;
    }
}

t_opcode truncar_file(int query_id, char *file, char *tag, int tamanio_nuevo) {

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    if(!existe_path(path_tag)) {
        log_error(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        free(path_tag);
        return FILE_TAG_NOT_FOUND;
    }
    if(tamanio_nuevo < 0 || tamanio_nuevo % BLOCK_SIZE != 0) {
        log_error(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. Tamaño nuevo inválido: %d", file, tag, tamanio_nuevo);
        return NOT_ENOUGH_SPACE;
    }

    char *file_tag = string_from_format("%s:%s", file, tag);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    void *lock = dictionary_get(dict_locks_tags, file_tag);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    pthread_rwlock_wrlock(lock);

    usleep(RETARDO_OPERACION * 1000); // Retardo

    // Validación inicial (que exista y tamaño válido)

    // Abrir metadata
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);

    // Si está committeado, no se puede truncar
    char *estado = config_get_string_value(config_metadata, "ESTADO");
    if(strcmp(estado, "COMMITED") == 0) {
        log_error(logger_storage, "Truncamiento del FILE:TAG %s:%s detenido. El TAG se encuentra en estado COMMITED", file, tag);
        free(path_tag);
        free(path_metadata);
        config_destroy(config_metadata);
        return WRITING_NOT_ALLOWED;
    }

    int tamanio_actual = config_get_int_value(config_metadata, "TAMAÑO");
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");

    int bloques_actuales = tamanio_actual / BLOCK_SIZE;
    int bloques_nuevos = tamanio_nuevo / BLOCK_SIZE;

    // CASO 1: TRUNCAR A UN TAMAÑO MENOR
    if(bloques_nuevos < bloques_actuales) {
        log_trace(logger_storage, "Reduciendo tamaño del FILE:TAG %s:%s de %d a %d bytes", file, tag, tamanio_actual, tamanio_nuevo);

        for(int i = bloques_nuevos; i < bloques_actuales; i++) {

            char *bloque_fisico = string_array_pop(bloques_fisicos);

            // Path al bloque físico
            char *path_bloque_fisico = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, atoi(bloque_fisico));

            // Path al bloque lógico
            char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);

            // Eliminar el hard link del bloque lógico
            unlink(path_bloque_logico);
            log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, i, atoi(bloque_fisico));

            // Chequear si nadie más referencia al bloque físico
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
        log_trace(logger_storage, "Ampliando tamaño del FILE:TAG %s:%s de %d a %d bytes", file, tag, tamanio_actual, tamanio_nuevo);

        for(int i = bloques_actuales; i < bloques_nuevos; i++) {

            // Path al bloque fisico 0
            char *path_bloque_fisco_0 = string_from_format("%s/block0000.dat", PATH_PHYSICAL_BLOCKS);

            // Path al bloque lógico nuevo
            char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, i);

            link(path_bloque_fisco_0, path_bloque_logico);
            // log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico 0", query_id, file, tag, i);

            // Asignar el bloque físico 0 (no committeado)
            string_array_push(&bloques_fisicos, string_itoa(0));

            free(path_bloque_fisco_0);
            free(path_bloque_logico);
        }

        char *bloques_texto = string_from_array(bloques_fisicos);
        config_set_value(config_metadata, "BLOCKS", bloques_texto);
        free(bloques_texto);

    }

    // CASO 3: TAMAÑO IGUAL
    else {
        log_trace(logger_storage, "Truncamiento del FILE:TAG %s:%s no realizado. Tamaño ya era %d bytes.", file, tag, tamanio_actual);
    }

    // Actualizar tamaño en metadata
    char *tamanio_texto = string_itoa(tamanio_nuevo);
    config_set_value(config_metadata, "TAMAÑO", tamanio_texto);
    config_save(config_metadata);

    pthread_rwlock_unlock(lock);

    // Liberar memoria
    free(file_tag);
    free(tamanio_texto);
    free(path_tag);
    free(path_metadata);
    string_array_destroy(bloques_fisicos);
    config_destroy(config_metadata);

    log_info(logger_storage, "##%d - File Truncado %s:%s - Tamaño: %d", query_id, file, tag, tamanio_nuevo);

    return OK;
}

t_opcode tag_file(int query_id, char *file_origen, char *tag_origen, char *file_destino, char *tag_destino) {

    char *path_tag_origen = string_from_format("%s/%s/%s", PATH_FILES, file_origen, tag_origen);
    char *path_tag_destino = string_from_format("%s/%s/%s", PATH_FILES, file_destino, tag_destino);

    // Validación inicial (que exista el tag origen y no exista el destino)
    if(!existe_path(path_tag_origen)) {
        log_error(logger_storage, "Tagueo desde %s:%s a %s:%s detenido. FILE:TAG origen no encontrado", file_origen, tag_origen, file_destino, tag_destino);
        free(path_tag_origen);
        return FILE_TAG_NOT_FOUND;
    }

    if(existe_path(path_tag_destino)) {
        log_error(logger_storage, "Tagueo desde %s:%s a %s:%s detenido. FILE:TAG destino ya existe", file_origen, tag_origen, file_destino, tag_destino);
        free(path_tag_origen);
        free(path_tag_destino);
        return FILE_TAG_ALREADY_EXISTS;
    }

    char *file_tag_origen = string_from_format("%s:%s", file_origen, tag_origen);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    void *lock = dictionary_get(dict_locks_tags, file_tag_origen);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    pthread_rwlock_rdlock(lock);

    usleep(RETARDO_OPERACION * 1000); // Retardo

    // Crear el nuevo FILE:TAG
    t_opcode resultado_creacion = crear_file(query_id, file_destino, tag_destino);

    if(resultado_creacion != OK) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag_origen));
        free(file_tag_origen);
        log_error(logger_storage, "Error creando el FILE:TAG %s:%s para el tagueo desde %s:%s", file_destino, tag_destino, file_origen, tag_origen);

        return resultado_creacion;
    }

    // Tomar los datos de las estructuras del FILE:TAG origen
    char *path_metadata_origen = string_from_format("%s/metadata.config", path_tag_origen);
    t_config *config_metadata_origen = config_create(path_metadata_origen);

    int tamanio_origen = config_get_int_value(config_metadata_origen, "TAMAÑO");
    char **bloques_fisicos_origen = config_get_array_value(config_metadata_origen, "BLOCKS");
    int bloques_origen = tamanio_origen / BLOCK_SIZE;

    free(path_tag_origen);
    free(path_metadata_origen);
    config_destroy(config_metadata_origen);

    // Abrir las estructuras del FILE:TAG destino
    char *path_logical_blocks_destino = string_from_format("%s/logical_blocks", path_tag_destino);
    char *path_metadata_destino = string_from_format("%s/metadata.config", path_tag_destino);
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
        log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d", query_id, file_destino, tag_destino, i, bloque_fisico);

        free(path_bloque_logico);
        free(path_bloque_fisico);
    }

    // Setear el mismo tamaño, misma lista de bloques físicos
    char *tamanio_texto = string_itoa(tamanio_origen);
    config_set_value(config_metadata_destino, "TAMAÑO", tamanio_texto);

    char *bloques_texto = string_from_array(bloques_fisicos_origen);
    config_set_value(config_metadata_destino, "BLOCKS", bloques_texto);

    config_save(config_metadata_destino);

    pthread_rwlock_unlock(lock);

    // Liberar memoria
    free(file_tag_origen);
    free(tamanio_texto);
    free(bloques_texto);
    free(path_tag_destino);
    free(path_logical_blocks_destino);
    free(path_metadata_destino);
    config_destroy(config_metadata_destino);
    string_array_destroy(bloques_fisicos_origen);

    log_info(logger_storage, "##%d - Tag creado %s:%s", query_id, file_destino, tag_destino);

    return OK;
}

t_opcode commit_tag(int query_id, char *file, char *tag) {

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    // Validación inicial (que exista)
    if(!existe_path(path_tag)) {
        log_error(logger_storage, "Commit del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        free(path_tag);
        return FILE_TAG_NOT_FOUND;
    }

    char *file_tag = string_from_format("%s:%s", file, tag);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    void *lock = dictionary_get(dict_locks_tags, file_tag);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    pthread_rwlock_wrlock(lock);

    usleep(RETARDO_OPERACION * 1000); // Retardo

    // Abrir metadata
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);

    // Si está committeado, no hacer nada
    char *estado = config_get_string_value(config_metadata, "ESTADO");
    if(strcmp(estado, "COMMITED") == 0) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_trace(logger_storage, "Commit del FILE:TAG %s:%s realizado. El TAG ya se encontraba en estado COMMITED", file, tag);
        free(file_tag);
        free(path_tag);
        free(path_metadata);
        config_destroy(config_metadata);
        return OK;
    }

    // Bloques
    char *path_logical_blocks = string_from_format("%s/logical_blocks", path_tag);
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");

    // Recorremos los bloques logicos y revisamos la tabla hash
    int cantidad_bloques = string_array_size(bloques_fisicos);

    for(int i = 0; i < cantidad_bloques; i++) {

        char *path_bloque_logico = string_from_format("%s/%06d.dat", path_logical_blocks, i);

        FILE *f = fopen(path_bloque_logico, "rb");
        if(!f) {
            log_error(logger_storage, "No se pudo abrir el bloque logico %d en: %s", i, path_bloque_logico);
            free(path_bloque_logico);
            free(path_tag);
            free(path_metadata);
            config_destroy(config_metadata);
            string_array_destroy(bloques_fisicos);
            abort();
        }

        // Leer contenido completo
        void *buffer = malloc(BLOCK_SIZE);
        fread(buffer, 1, BLOCK_SIZE, f);
        fclose(f);

        // Calcular hash
        char *hash = crypto_md5(buffer, BLOCK_SIZE);

        free(buffer);

        char *bloque_preexistente = obtener_bloque_hash(hash);

        // Chequear si el hash está en la tabla
        if(bloque_preexistente != NULL) {

            // HASH YA EXISTE → deduplicar

            log_trace(logger_storage, "Commit FILE:TAG %s:%s : Bloque existente en la tabla hash encontrado para bloque lógico %d: %s", file, tag, i, bloque_preexistente + strlen("block"));

            // Tomar bloque físico actual
            char *bloque_fisico_viejo = strdup(bloques_fisicos[i]);

            // Si el bloque es el mismo, no hacer nada
            if(atoi(bloque_fisico_viejo) == atoi(bloque_preexistente + strlen("block"))) {
                free(path_bloque_logico);
                free(hash);
                continue;
            }

            char *path_bloque_fisico_viejo = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, atoi(bloque_fisico_viejo));

            // Deslinkear el bloque logico
            unlink(path_bloque_logico);
            log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, i, atoi(bloque_fisico_viejo));

            // Chequear si nadie más referencia al bloque físico
            liberar_bloque_si_corrresponde(query_id, path_bloque_fisico_viejo, atoi(bloque_fisico_viejo));

            // Actualizar el bloque físico en la metadata
            free(bloques_fisicos[i]);
            bloques_fisicos[i] = string_itoa(atoi(bloque_preexistente + strlen("block")));

            char *bloque_fisico_nuevo = bloques_fisicos[i];
            char *path_bloque_fisico_nuevo = string_from_format("%s/%s.dat", PATH_PHYSICAL_BLOCKS, bloque_preexistente);

            // Reapuntar el bloque lógico
            link(path_bloque_fisico_nuevo, path_bloque_logico);
            log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, i, atoi(bloque_fisico_nuevo));

            log_info(logger_storage, "##%d - %s:%s Bloque Lógico %d se reasigna de %s a %d", query_id, file, tag, i, bloque_fisico_viejo, atoi(bloque_fisico_nuevo));

            free(path_bloque_fisico_nuevo);
            free(path_bloque_fisico_viejo);
            free(bloque_fisico_viejo);

        } else {

            // NUEVO HASH → agregar a tabla hash
            char *bloque_fisico_actual = string_from_format("block%04d", atoi(bloques_fisicos[i]));

            agregar_bloque_hash(hash, bloque_fisico_actual);

            log_trace(logger_storage, "Commit FILE:TAG %s:%s : Hash nuevo agregado para bloque físico %s", file, tag, bloque_fisico_actual);

            free(bloque_fisico_actual);
        }

        free(path_bloque_logico);
        free(hash);
    }

    // Actualizar estado en metadata
    config_set_value(config_metadata, "ESTADO", "COMMITED");
    char *bloques_texto = string_from_array(bloques_fisicos);
    config_set_value(config_metadata, "BLOCKS", bloques_texto);
    config_save(config_metadata);

    pthread_rwlock_unlock(lock);

    // Liberar memoria
    free(file_tag);
    free(bloques_texto);
    free(path_tag);
    free(path_metadata);
    free(path_logical_blocks);
    string_array_destroy(bloques_fisicos);
    config_destroy(config_metadata);

    log_info(logger_storage, "##%d - Commit de File:Tag %s:%s", query_id, file, tag);

    return OK;
}

t_opcode escribir_bloque(int query_id, char *file, char *tag, void *buffer, int bloque_logico) {

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    // Validación inicial (que exista)
    if(!existe_path(path_tag)) {
        log_error(logger_storage, "Escritura del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        free(path_tag);
        return FILE_TAG_NOT_FOUND;
    }

    char *file_tag = string_from_format("%s:%s", file, tag);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    void *lock = dictionary_get(dict_locks_tags, file_tag);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    pthread_rwlock_wrlock(lock);

    usleep(RETARDO_OPERACION * 1000); // Retardo

    // Abrir metadata
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);

    // Si está committeado, no se puede escribir
    char *estado = config_get_string_value(config_metadata, "ESTADO");
    if(strcmp(estado, "COMMITED") == 0) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_error(logger_storage, "Escritura del FILE:TAG %s:%s detenido. El TAG se encuentra en estado COMMITED", file, tag);
        free(path_tag);
        free(path_metadata);
        free(file_tag);
        config_destroy(config_metadata);
        return WRITING_NOT_ALLOWED;
    }

    // Bloques fisicos asignados
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");

    // Path al bloque lógico
    char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    if(!existe_path(path_bloque_logico)) {
        pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
        log_error(logger_storage, "Escritura del FILE:TAG %s:%s detenido. Fuera de limites. El bloque lógico %d no existe", file, tag, bloque_logico);
        free(path_tag);
        free(path_metadata);
        free(path_bloque_logico);
        string_array_destroy(bloques_fisicos);
        config_destroy(config_metadata);
        return OFF_LIMITS;
    }

    // Numero de bloque fisico asignado al bloque logico
    int bloque_fisico = atoi(bloques_fisicos[bloque_logico]);
    char *path_bloque_fisico_actual = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, bloque_fisico);
    char *path_bloque_fisico_final = NULL;

    // Si el bloque fisico es 0, hay que asignar uno nuevo. Si no es cero, hay que fijarse que el bloque logico sea el unico que apunta al bloque fisico (hardlinks)
    if(bloque_fisico == 0) {

        // Asignar un bloque físico libre
        int bloque_libre = buscar_bloque_libre_y_ocuparlo(query_id);
        if(bloque_libre == -1) {
            pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));

            log_error(logger_storage, "Escritura del FILE:TAG %s:%s detenido. No hay bloques físicos libres disponibles", file, tag);

            free(path_tag);
            free(path_metadata);
            free(path_bloque_logico);
            string_array_destroy(bloques_fisicos);
            config_destroy(config_metadata);

            return NOT_ENOUGH_SPACE;
        }

        // Deslinkear el bloque lógico del bloque físico 0
        unlink(path_bloque_logico);
        log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, bloque_logico, bloque_fisico);

        free(path_bloque_fisico_actual);

        // Asignar el nuevo bloque físico al bloque lógico
        path_bloque_fisico_final = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, bloque_libre);

        link(path_bloque_fisico_final, path_bloque_logico); // Linkear el bloque lógico al nuevo bloque físico
        log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, bloque_logico, bloque_libre);

        // Actualizar el bloque físico asignado en la metadata
        free(bloques_fisicos[bloque_logico]);
        bloques_fisicos[bloque_logico] = string_itoa(bloque_libre);

        char *bloques_texto = string_from_array(bloques_fisicos);
        config_set_value(config_metadata, "BLOCKS", bloques_texto);
        config_save(config_metadata);

        free(bloques_texto);

        log_trace(logger_storage, "Bloque físico %d asignado al bloque lógico %d del FILE:TAG %s:%s", bloque_libre, bloque_logico, file, tag);

    } else {

        // Chequear si nadie más referencia al bloque físico
        struct stat st;
        if(stat(path_bloque_fisico_actual, &st) == 0) {
            if(st.st_nlink > 2) {

                log_trace(logger_storage, "Bloque físico %d está siendo usado por más de un bloque lógico", bloque_fisico);

                // Se esta usando por mas de un bloque logico → asignar otro bloque físico libre
                int bloque_libre = buscar_bloque_libre_y_ocuparlo(query_id);
                if(bloque_libre == -1) {
                    pthread_rwlock_unlock(dictionary_get(dict_locks_tags, file_tag));
                    log_error(logger_storage, "Escritura del FILE:TAG %s:%s detenido. No hay bloques físicos libres disponibles", file, tag);
                    free(path_tag);
                    free(path_metadata);
                    free(path_bloque_logico);
                    string_array_destroy(bloques_fisicos);
                    config_destroy(config_metadata);
                    return NOT_ENOUGH_SPACE;
                }

                // Deslinkear el bloque lógico del bloque físico 0
                unlink(path_bloque_logico);
                log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, bloque_logico, bloque_fisico);

                free(path_bloque_fisico_actual);

                // Asignar el nuevo bloque físico al bloque lógico
                path_bloque_fisico_final = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, bloque_libre);

                link(path_bloque_fisico_final, path_bloque_logico); // Linkear el bloque lógico al nuevo bloque físico
                log_info(logger_storage, "##%d - %s:%s Se agregó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, bloque_logico, bloque_libre);

                // Actualizar el bloque físico asignado en la metadata
                free(bloques_fisicos[bloque_logico]);
                bloques_fisicos[bloque_logico] = string_itoa(bloque_libre);

                char *bloques_texto = string_from_array(bloques_fisicos);
                config_set_value(config_metadata, "BLOCKS", bloques_texto);
                config_save(config_metadata);

                free(bloques_texto);

                log_trace(logger_storage, "Bloque físico %d asignado al bloque lógico %d del FILE:TAG %s:%s", bloque_libre, bloque_logico, file, tag);

            } else {

                path_bloque_fisico_final = strdup(path_bloque_fisico_actual);
                free(path_bloque_fisico_actual);
                log_trace(logger_storage, "Bloque físico %d es único para el bloque lógico %d. No se reasigna.", bloque_fisico, bloque_logico);
            }
        }
    }

    usleep(RETARDO_ACCESO_BLOQUE * 1000); // Retardo

    // Escribir el buffer en el bloque físico final
    FILE *f = fopen(path_bloque_fisico_final, "rb+");
    if(!f) {
        log_error(logger_storage, "No se pudo abrir el bloque físico en: %s", path_bloque_fisico_final);
        free(path_tag);
        free(path_metadata);
        free(path_bloque_logico);
        free(path_bloque_fisico_final);
        string_array_destroy(bloques_fisicos);
        config_destroy(config_metadata);
        abort();
    }

    fwrite(buffer, 1, BLOCK_SIZE, f);
    fclose(f);

    pthread_rwlock_unlock(lock);

    // Liberar memoria
    free(path_tag);
    free(path_metadata);
    free(path_bloque_logico);
    free(path_bloque_fisico_final);
    free(file_tag);
    string_array_destroy(bloques_fisicos);
    config_destroy(config_metadata);

    log_info(logger_storage, "##%d - Bloque Lógico Escrito %s:%s - Número de Bloque: %d", query_id, file, tag, bloque_logico);

    return OK;
}

t_opcode leer_bloque(int query_id, char *file, char *tag, void *buffer, int bloque_logico) {

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    // Validación inicial (que exista)
    if(!existe_path(path_tag)) {
        log_error(logger_storage, "Lectura del FILE:TAG %s:%s detenido. FILE:TAG no encontrado", file, tag);
        free(path_tag);
        return FILE_TAG_NOT_FOUND;
    }

    // Path al bloque lógico
    char *path_bloque_logico = string_from_format("%s/logical_blocks/%06d.dat", path_tag, bloque_logico);

    if(!existe_path(path_bloque_logico)) {
        log_error(logger_storage, "Lectura del FILE:TAG %s:%s detenida. Fuera de limites. El bloque lógico %d no existe", file, tag, bloque_logico);
        free(path_tag);
        free(path_bloque_logico);
        return OFF_LIMITS;
    }

    char *file_tag = string_from_format("%s:%s", file, tag);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    void *lock = dictionary_get(dict_locks_tags, file_tag);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    pthread_rwlock_rdlock(lock);

    usleep(RETARDO_OPERACION * 1000);     // Retardo en segundos
    usleep(RETARDO_ACCESO_BLOQUE * 1000); // Retardo en segundos para leer el bloque

    FILE *f = fopen(path_bloque_logico, "rb");
    if(!f) {
        log_error(logger_storage, "No se pudo abrir el bloque logico %d en: %s", bloque_logico, path_bloque_logico);
        free(path_tag);
        free(path_bloque_logico);
        free(file_tag);
        abort();
    }

    fread(buffer, 1, BLOCK_SIZE, f);
    fclose(f);

    pthread_rwlock_unlock(lock);

    // Liberar memoria
    free(path_tag);
    free(path_bloque_logico);
    free(file_tag);

    log_info(logger_storage, "##%d - Bloque Lógico Leído %s:%s - Número de Bloque: %d", query_id, file, tag, bloque_logico);
    log_debug(logger_storage, "##%d - Contenido leído: %.*s", query_id, BLOCK_SIZE, (char *)buffer);

    return OK;
}

t_opcode eliminar_tag(int query_id, char *file, char *tag) {

    char *path_tag = string_from_format("%s/%s/%s", PATH_FILES, file, tag);

    // Validación inicial (que exista y que no sea el initial_file)
    if(!existe_path(path_tag)) {
        log_error(logger_storage, "Eliminación del FILE:TAG %s:%s detenida. FILE:TAG no encontrado", file, tag);
        free(path_tag);
        return FILE_TAG_NOT_FOUND;
    }

    if(strcmp(file, "initial_file") == 0 && strcmp(tag, "BASE") == 0) {
        log_error(logger_storage, "Eliminación del FILE:TAG %s:%s detenida. No se puede eliminar el initial_file", file, tag);
        free(path_tag);
        return WRITING_NOT_ALLOWED;
    }

    char *file_tag = string_from_format("%s:%s", file, tag);

    pthread_mutex_lock(&mutex_dict_locks_tags);
    void *lock = dictionary_remove(dict_locks_tags, file_tag);
    pthread_mutex_unlock(&mutex_dict_locks_tags);

    pthread_rwlock_wrlock(lock);

    usleep(RETARDO_OPERACION * 1000); // Retardo en segundos

    // Abrir metadata
    char *path_metadata = string_from_format("%s/metadata.config", path_tag);
    t_config *config_metadata = config_create(path_metadata);

    // Bloques
    char *path_logical_blocks = string_from_format("%s/logical_blocks", path_tag);
    char **bloques_fisicos = config_get_array_value(config_metadata, "BLOCKS");

    // Recorremos los bloques logicos y revisamos la tabla hash
    int cantidad_bloques = string_array_size(bloques_fisicos);

    for(int i = cantidad_bloques - 1; i >= 0; i--) {

        char *path_bloque_logico = string_from_format("%s/%06d.dat", path_logical_blocks, i);

        // Deslinkear el bloque logico
        unlink(path_bloque_logico);
        log_info(logger_storage, "##%d - %s:%s Se eliminó el hard link del bloque lógico %d al bloque físico %d", query_id, file, tag, i, atoi(bloques_fisicos[i]));

        remove(path_bloque_logico);

        // Liberar bloque físico actual
        char *bloque_fisico = string_array_pop(bloques_fisicos);
        char *path_bloque_fisico = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, atoi(bloque_fisico));

        // Chequear si nadie más referencia al bloque físico
        liberar_bloque_si_corrresponde(query_id, path_bloque_fisico, atoi(bloque_fisico));

        free(path_bloque_fisico);
        free(path_bloque_logico);
        free(bloque_fisico);
    }

    // Eliminar metadata y directorios
    rmdir(path_logical_blocks);
    config_destroy(config_metadata);
    remove(path_metadata);
    rmdir(path_tag);

    pthread_rwlock_unlock(lock);

    // Eliminar el lock del diccionario
    pthread_rwlock_destroy((pthread_rwlock_t *)lock);
    free(lock);

    // Liberar memoria
    free(file_tag);
    free(path_tag);
    free(path_metadata);
    free(path_logical_blocks);
    string_array_destroy(bloques_fisicos);

    log_info(logger_storage, "##%d - Tag Eliminado %s:%s", query_id, file, tag);

    return OK;
}

/*********************************************/
// Funciones auxiliares
/*********************************************/

bool existe_path(char *path) {
    struct stat st;
    bool existe = (stat(path, &st) == 0);
    return existe;
}

char *string_from_array(char **array) {
    char *resultado = string_new();
    string_append(&resultado, "[");

    // Iteramos hasta que encontremos un NULL (fin del array de strings)
    for(int i = 0; array[i] != NULL; i++) {
        string_append(&resultado, array[i]);

        // Si el siguiente elemento no es NULL, agregamos la coma
        if(array[i + 1] != NULL) {
            string_append(&resultado, ",");
        }
    }

    string_append(&resultado, "]");
    return resultado;
}