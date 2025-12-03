#ifndef OPERACIONES_H_
#define OPERACIONES_H_

#include "bitmap.h"
#include "gestor_storage.h"

/*********************************************/
// Operaciones de Storage
/*********************************************/

t_opcode crear_file(char *, char *);
t_opcode truncar_file(char *, char *, int);
t_opcode tag_file(char *, char *, char *, char *);
t_opcode commit_tag(char *, char *);
t_opcode escribir_bloque(char *, char *, void *, int);
t_opcode leer_bloque(char *, char *, void *, int);
t_opcode eliminar_tag(char *, char *);

/*********************************************/
// Funciones auxiliares
/*********************************************/

bool existe_path(char *);
char *string_from_array(char **);

#endif