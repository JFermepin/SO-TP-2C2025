#ifndef GESTOR_STORAGE_H_
#define GESTOR_STORAGE_H_

// Este archivo contiene las definiciones globales de Storage.
// SOLO debe incluirse en storage.c. NO incluir en otros modulos
// para evitar problemas con el linker (multiples defs)

#include "../../utils/src/protocolo/protocolo.h"
#include "../../utils/src/servidor/servidor.h"
#include <commons/config.h>
#include <commons/log.h>
#include <commons/string.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

// Variables generales
extern int q_workers;

// Logger y config
extern t_log *logger_storage;
extern t_config *config_storage;

// BLOCK Y FS
extern int BLOCK_SIZE;
extern int FS_SIZE;
void leer_superblock(void);
void validar_superblock(void);
void formatear_fs(void);
void inicializar_fs(void);

// Variables del config
extern char *PUERTO_ESCUCHA;
extern bool FRESH_START;
extern char *PUNTO_MONTAJE;
extern char *RETARDO_OPERACION;
extern char *RETARDO_ACCESO_BLOQUE;
extern char *LOG_LEVEL;

// FDs
extern int fd_storage;

#endif