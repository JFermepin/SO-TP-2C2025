#ifndef OPERACIONES_H_
#define OPERACIONES_H_

#include "gestor_storage.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(char *, char *);
t_opcode truncar_file(char *, char *, int);

/*********************************************/
// Funciones auxiliares
/*********************************************/

bool existe_directorio(char *);
bool existe_archivo(char *);
char *string_from_array(char **);

#endif