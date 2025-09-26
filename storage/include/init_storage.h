#ifndef INIT_STORAGE_H_
#define INIT_STORAGE_H_

#include "gestor_storage.h"

// BLOCK Y FS
extern int BLOCK_SIZE;
extern int FS_SIZE;

void inicializar_storage();
void inicializar_logger_storage();
void inicializar_config_storage();
void inicializar_fs();
void inicializar_paths();

#endif