#ifndef GESTOR_STORAGE_H_
#define GESTOR_STORAGE_H_

// Este archivo contiene las definiciones globales de Storage.
// SOLO debe incluirse en storage.c. NO incluir en otros modulos
// para evitar problemas con el linker (multiples defs)

#include "../../utils/src/protocolo/protocolo.h"
#include "../../utils/src/servidor/servidor.h"
#include <commons/bitarray.h>
#include <commons/config.h>
#include <commons/crypto.h>
#include <commons/log.h>
#include <commons/memory.h>
#include <commons/string.h>
#include <dirent.h>
#include <errno.h>
// #include <fcntl.h> // CHEQUEAR si usar esta biblioteca o usar directamente stdio.h para manejo de archivos
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

// Variables generales
extern int Q_WORKERS;

// Logger y config
extern t_log *logger_storage;
extern t_config *config_storage;

// Variables del config
extern char *PUERTO_ESCUCHA;
extern char *FRESH_START;
extern char *PUNTO_MONTAJE;
extern int RETARDO_OPERACION;
extern int RETARDO_ACCESO_BLOQUE;
extern char *LOG_LEVEL;

// BLOCK Y FS
extern int FS_SIZE;
extern int BLOCK_SIZE;
extern int BLOCK_COUNT;

// PATHS DE USO RECURRENTE
extern char *PATH_BITMAP;
extern char *PATH_BLOCKS_HASH;
extern char *PATH_FILES;
extern char *PATH_PHYSICAL_BLOCKS;

// BITMAP
extern t_bitarray *bitmap;

// TABLA HASH
extern t_config *tabla_hash;

// FDs
extern int fd_storage;

// Semaforos para el bitmap y tabla hash
extern pthread_mutex_t mutex_bitmap;
extern pthread_rwlock_t lock_tabla_hash;

// Diccionario de locks para FILE:TAGS
extern pthread_mutex_t mutex_dict_locks_tags;
extern t_dictionary *dict_locks_tags;

#endif