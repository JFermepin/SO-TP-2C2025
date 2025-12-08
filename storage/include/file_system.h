#ifndef FILE_SYSTEM_H_
#define FILE_SYSTEM_H_

#include "gestor_storage.h"

void formatear_fs();
void crear_espacio_fisico();
void formatear_directorio(char *, char *);
void comprobar_fs();
void leer_superblock();
void crear_espacio_logico();
void restaurar_locks_existentes();

#endif
