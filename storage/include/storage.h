#ifndef STORAGE_H_
#define STORAGE_H_

#include "gestor_storage.h"

// Variables generales
int Q_WORKERS = 0;

// Logger y config
t_log *logger_storage;
t_config *config_storage;

// Variables del config
char *PUERTO_ESCUCHA;
char *FRESH_START;
char *PUNTO_MONTAJE;
int RETARDO_OPERACION;
int RETARDO_ACCESO_BLOQUE;
char *LOG_LEVEL;

// Variables del superblock
int FS_SIZE;
int BLOCK_SIZE;
int BLOCK_COUNT;

// PATHS DE USO RECURRENTE
char *PATH_BITMAP;
char *PATH_BLOCKS_HASH;
char *PATH_FILES;
char *PATH_PHYSICAL_BLOCKS;

// BITMAP
t_bitarray *bitmap;

// TABLA HASH
t_config *tabla_hash;

// FDs
int fd_storage;

// Semaforos para el bitmap y tabla hash
pthread_mutex_t mutex_bitmap;
pthread_rwlock_t lock_tabla_hash;

// Diccionario de locks para FILE:TAGS
pthread_mutex_t mutex_dict_locks_tags;
t_dictionary *dict_locks_tags;

#endif