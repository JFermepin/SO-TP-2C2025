#ifndef INIT_STORAGE_H_
#define INIT_STORAGE_H_

#include "gestor_storage.h"
#include <sys/stat.h>
#include <sys/types.h>

void inicializar_storage();
void inicializar_logger_storage();
void inicializar_config_storage();
void inicializar_fs();
void formatear_fs();
void validar_superblock();
#endif