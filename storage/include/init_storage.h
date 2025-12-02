#ifndef INIT_STORAGE_H_
#define INIT_STORAGE_H_

#include "gestor_storage.h"

void inicializar_storage(char *archivo_config);
void inicializar_logger_storage();
void inicializar_config_storage(char *archivo_config);
void inicializar_semaforos();
void inicializar_fs();
void inicializar_paths();

#endif