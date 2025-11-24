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

void comprobacion_fs() {
    leer_superblock();
    inicializar_paths();
    cargar_bitmap_existente();
    cargar_tabla_hash_existente();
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
void cargar_bitmap_existente() {

    int tam_bitmap = (BLOCK_COUNT + 7) / 8;

    int fd = open(PATH_BITMAP, O_RDWR);
    if(fd < 0) {
        log_error(logger_storage, "No existe bitmap.bin en %s", PATH_BITMAP);
        exit(EXIT_FAILURE);
    }

    void *mapeo = mmap(NULL, tam_bitmap, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if(mapeo == MAP_FAILED) {
        log_error(logger_storage, "Error al mapear bitmap existente");
        exit(EXIT_FAILURE);
    }

    bitmap = bitarray_create_with_mode(mapeo, tam_bitmap, MSB_FIRST);

    log_info(logger_storage, "Bitmap existente cargado correctamente (%d bytes)", tam_bitmap);

    close(fd);
}
void cargar_tabla_hash_existente() {

    if(!existe_archivo(PATH_BLOCKS_HASH)) {
        log_warning(logger_storage, "No existe blocks_hash_index.config, creando uno vacío");
        FILE *f = fopen(PATH_BLOCKS_HASH, "w");
        fclose(f);
    }

    tabla_hash = config_create(PATH_BLOCKS_HASH);
    if(!tabla_hash) {
        log_error(logger_storage, "No se pudo leer tabla hash existente");
        exit(EXIT_FAILURE);
    }

    log_info(logger_storage, "Tabla hash cargada correctamente.");
}
