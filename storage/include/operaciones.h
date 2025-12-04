#ifndef OPERACIONES_H_
#define OPERACIONES_H_

#include "bitmap.h"
#include "gestor_storage.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(int, char *, char *);
t_opcode truncar_file(int, char *, char *, int);
t_opcode tag_file(int, char *, char *, char *, char *);
t_opcode commit_tag(int, char *, char *);
t_opcode escribir_bloque(int, char *, char *, void *, int);
t_opcode leer_bloque(int, char *, char *, void *, int);
t_opcode eliminar_tag(int, char *, char *);

/*********************************************/
// Funciones auxiliares
/*********************************************/

bool existe_path(char *);
char *string_from_array(char **);

#endif