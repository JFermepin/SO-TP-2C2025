#ifndef OPERACIONES_H_
#define OPERACIONES_H_

#include "gestor_storage.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(char *, char *);
t_opcode truncar_file(char *, char *, int);
t_opcode tag_file(char *, char *, char *, char *);
t_opcode commit_file(char *, char *);

/*********************************************/
// Funciones auxiliares
/*********************************************/

bool existe_path(char *);
char *string_from_array(char **);

#endif