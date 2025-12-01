#ifndef STORAGE_H_
#define STORAGE_H_

#include "gestor_storage.h"
#include "init_storage.h"

// Variables generales
int q_workers = 0;

// Logger y config
t_log *logger_storage;
t_config *config_storage;

// Variables del config
char *PUERTO_ESCUCHA;
bool FRESH_START;
char *PUNTO_MONTAJE;
char *RETARDO_OPERACION;
char *RETARDO_ACCESO_BLOQUE;
char *LOG_LEVEL;

// Variables del superblock
int BLOCK_SIZE;
int FS_SIZE;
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

#endif