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
    char *zero_string = string_repeat('0', BLOCK_SIZE); // Relleno del bloque con ceros

    for(int i = 0; i < BLOCK_COUNT; i++) {
        char *path_bloque = string_from_format("%s/block%04d.dat", PATH_PHYSICAL_BLOCKS, i);

        FILE *archivo_bloque = fopen(path_bloque, "wb");
        if(!archivo_bloque) {
            log_error(logger_storage, "Error abriendo el bloque fisico %d en %s", i, path_bloque);
            free(zero_string);
            free(path_bloque);
            exit(EXIT_FAILURE);
        }

        size_t escritos = fwrite(zero_string, sizeof(char), BLOCK_SIZE, archivo_bloque);
        if(escritos != BLOCK_SIZE) {
            log_error(logger_storage, "Error escribiendo en el bloque fisico %d en %s", i, path_bloque);
            fclose(archivo_bloque);
            free(zero_string);
            free(path_bloque);
            exit(EXIT_FAILURE);
        }

        fclose(archivo_bloque);
        free(path_bloque);
    }

    free(zero_string);
    log_info(logger_storage, "Espacio fisico del FS creado correctamente: %d bloques de %d bytes", BLOCK_COUNT, BLOCK_SIZE);
}

void crear_espacio_logico() {
    mkdir(PATH_FILES, 0777);
    log_info(logger_storage, "Espacio logico del FS creado correctamente en %s", PATH_FILES);
    crear_file("initial_file", "BASE");
}

/*********************************************/
// Validacion del FS existente (FRESH_START = FALSE)
/*********************************************/

void validar_fs() {
    leer_superblock();
    comprobar_estado_bitmap();
    //     validar_tabla_hash();
    //     validar_files();
} // TODO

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
void comprobar_estado_bitmap() {

    log_info(logger_storage, "revisando estado de bitmap.bin en %s", PATH_BITMAP);

    // tengo que verificar el tamaño igual a (BLOCK_COUNT + 7)/8
    int tam_bitmap = (BLOCK_COUNT + 7) / 8;

    if(!existe_archivo(PATH_BITMAP)) {
        log_error(logger_storage, "bitmap.bin no encontrado en %s , FS corrupto", PATH_BITMAP);
        exit(EXIT_FAILURE);
    }
    // abro archivo en modo lect/esc
    FILE *archivo = fopen(PATH_BITMAP, "rb+");
    if(!archivo) {
        log_error(logger_storage, "No se pudo abrir bitmap.bin");
        exit(EXIT_FAILURE);
    }

    int fd = fileno(archivo); // fileno retorna el file descriptor de fp

    if(fd == -1) {
        log_error(logger_storage, "Error obteniendo file descriptor para bitmap.bin");
        fclose(archivo);
        exit(EXIT_FAILURE);
    }

    fseek(archivo, 0, SEEK_END);
    long size = ftell(archivo);
    fseek(archivo, 0, SEEK_SET);

    if(size != tam_bitmap) {
        log_error(logger_storage, "bitmap.bin tiene tamaño incorrecto (%ld bytes). Debería ser %d. FS corrupto.", size, tam_bitmap);
        fclose(archivo);
        exit(EXIT_FAILURE);
    }

    void *map = mmap(NULL, tam_bitmap, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    // la pag dice que solo se va a usar el map fixed
    // en NULL no deberia ir la direccion? osea el path

    if(map == MAP_FAILED) {
        log_error(logger_storage, "Error en mmap() del bitmap existente");
        fclose(archivo);
        exit(EXIT_FAILURE);
    }
    // Crear bitarray sobre el contenido existente (NO se escribe nada)
    bitmap = bitarray_create_with_mode(map, tam_bitmap, MSB_FIRST);
    if(bitmap == NULL) {
        log_error(logger_storage, "No se pudo crear bitarray desde bitmap existente");
        munmap(map, tam_bitmap);
        fclose(archivo);
        exit(EXIT_FAILURE);
    }

    log_info(logger_storage, "Bitmap existente cargado correctamente.");

    // Bloque 0 debe estar ocupado
    if(bitarray_test_bit(bitmap, 0) == 0) {
        log_warning(logger_storage, "Bloque 0 debería estar reservado, corrigiendo...");
        bitarray_set_bit(bitmap, 0);
        msync(map, tam_bitmap, MS_SYNC);
    }

    log_info(logger_storage, "Bitmap validado correctamente.");
}