#ifndef HASH_H_
#define HASH_H_

#include "gestor_storage.h"

void crear_tabla_hash();
void cargar_tabla_hash();
char *obtener_bloque_hash(char *);
void agregar_bloque_hash(char *, char *);
void eliminar_bloque_hash(char *, char *);

#endif