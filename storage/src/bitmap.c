#include "../include/bitmap.h"
#include "../include/hash.h"
#include "../include/operaciones.h"

void crear_bitmap() {
    int tam_bitmap = (BLOCK_COUNT + 7) / 8; // Tamaño del bitmap en bytes (redondeado hacia arriba)

    // Crear el archivo
    FILE *archivo_bitmap = fopen(PATH_BITMAP, "wb+");
    if(archivo_bitmap == NULL) {
        log_error(logger_storage, "Error al crear bitmap.bin");
        abort();
    }

    int fd = fileno(archivo_bitmap);
    if(fd == -1) {
        log_error(logger_storage, "Error al obtener el descriptor de archivo de bitmap.bin");
        fclose(archivo_bitmap);
        abort();
    }

    // Ajustar el tamaño del archivo
    if(ftruncate(fd, tam_bitmap) == -1) {
        log_error(logger_storage, "Error al ajustar el tamaño de bitmap.bin");
        fclose(archivo_bitmap);
        abort();
    }

    // Mapear el archivo a memoria
    void *mapeo = mmap(NULL, tam_bitmap, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if(mapeo == MAP_FAILED) {
        log_error(logger_storage, "Error al mapear bitmap.bin a memoria");
        fclose(archivo_bitmap);
        abort();
    }

    // Inicializar todos los bits en 0 (bloques libres)
    memset(mapeo, 0, tam_bitmap);

    // Crear el bitarray
    bitmap = bitarray_create_with_mode(mapeo, tam_bitmap, MSB_FIRST);
    if(bitmap == NULL) {
        log_error(logger_storage, "Error al crear el bitarray para el bitmap");
        munmap(mapeo, tam_bitmap);
        fclose(archivo_bitmap);
        abort();
    }

    // Sincronizar los cambios
    if(msync(mapeo, tam_bitmap, MS_SYNC) == -1) {
        log_error(logger_storage, "Error al sincronizar el bitmap con el archivo");
    }

    bitarray_set_bit(bitmap, 0); // Marcar bloque 0 como usado
    msync(bitmap->bitarray, bitmap->size, MS_SYNC);

    log_info(logger_storage, "Bitmap creado con %d bloques (%d bytes)", BLOCK_COUNT, tam_bitmap);
}

void cargar_bitmap() {

    if(!existe_path(PATH_BITMAP)) {
        log_error(logger_storage, "No existe bitmap.bin en %s", PATH_BITMAP);
        abort();
    }

    int tam_bitmap = (BLOCK_COUNT + 7) / 8;

    // Cargar el archivo
    FILE *archivo_bitmap = fopen(PATH_BITMAP, "rb+");
    if(archivo_bitmap == NULL) {
        log_error(logger_storage, "Error al crear bitmap.bin");
        abort();
    }

    int fd = fileno(archivo_bitmap);
    if(fd == -1) {
        log_error(logger_storage, "Error al obtener el descriptor de archivo de bitmap.bin");
        fclose(archivo_bitmap);
        abort();
    }

    void *mapeo = mmap(NULL, tam_bitmap, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if(mapeo == MAP_FAILED) {
        log_error(logger_storage, "Error al mapear bitmap existente");
        abort();
    }

    bitmap = bitarray_create_with_mode(mapeo, tam_bitmap, MSB_FIRST);
    if(bitmap == NULL) {
        log_error(logger_storage, "Error al crear el bitarray para el bitmap");
        munmap(mapeo, tam_bitmap);
        fclose(archivo_bitmap);
        abort();
    }

    // Sincronizar los cambios
    if(msync(mapeo, tam_bitmap, MS_SYNC) == -1) {
        log_error(logger_storage, "Error al sincronizar el bitmap con el archivo");
    }

    log_info(logger_storage, "Bitmap existente cargado correctamente (%d bytes)", tam_bitmap);
}

int buscar_bloque_libre_y_ocuparlo(int query_id) {

    // Recorremos los bits del bitmap buscando un bloque libre (empezando desde el 1, ya que el 0 está reservado)

    pthread_mutex_lock(&mutex_bitmap);

    for(int i = 1; i < BLOCK_COUNT; i++) {
        if(bitarray_test_bit(bitmap, i) == 0) {

            bitarray_set_bit(bitmap, i); // Marcar el bloque como usado
            msync(bitmap->bitarray, bitmap->size, MS_SYNC);

            pthread_mutex_unlock(&mutex_bitmap);
            log_info(logger_storage, "##%d - Bloque Físico Reservado - Número de Bloque: %d", query_id, i);

            return i;
        }
    }

    pthread_mutex_unlock(&mutex_bitmap);

    log_trace(logger_storage, "No se encontraron bloques libres");

    return -1;
}

void liberar_bloque_si_corrresponde(int query_id, char *path_bloque_fisico, int bloque_fisico) {

    if(bloque_fisico != 0) {
        struct stat st;
        if(stat(path_bloque_fisico, &st) == 0) {
            if(st.st_nlink == 1) {
                // Nadie más lo usa → liberar en bitmap
                pthread_mutex_lock(&mutex_bitmap);

                bitarray_clean_bit(bitmap, bloque_fisico); // Marcar el bloque como libre
                msync(bitmap->bitarray, bitmap->size, MS_SYNC);

                FILE *f = fopen(path_bloque_fisico, "rb");
                if(!f) {
                    log_error(logger_storage, "No se pudo abrir el bloque fisico %d en: %s", bloque_fisico, path_bloque_fisico);
                    free(path_bloque_fisico);
                    abort();
                }

                // Leer contenido completo
                void *buffer = malloc(BLOCK_SIZE);
                fread(buffer, 1, BLOCK_SIZE, f);
                fclose(f);

                // Calcular hash
                char *hash = crypto_md5(buffer, BLOCK_SIZE);

                free(buffer);

                char *nombre_bloque_fisico = string_from_format("block%04d", bloque_fisico);
                eliminar_bloque_hash(hash, nombre_bloque_fisico); // Eliminar hash en caso de que exista en la tabla

                free(nombre_bloque_fisico);
                free(hash);

                pthread_mutex_unlock(&mutex_bitmap);
                log_info(logger_storage, "##%d - Bloque Físico Liberado - Número de Bloque: %d", query_id, bloque_fisico);
            }
        }
    }
}