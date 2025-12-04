#ifndef BITMAP_H_
#define BITMAP_H_

#include "gestor_storage.h"

void crear_bitmap();
void cargar_bitmap();
int buscar_bloque_libre_y_ocuparlo();
void liberar_bloque_si_corrresponde(char *, int);

#endif