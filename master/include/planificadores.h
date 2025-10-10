#ifndef PLANIFICADORES_H_
#define PLANIFICADORES_H_

#include "gestor_master.h"
#include "estructuras.h"
#include "monitores_sem.h"


//extern tipo_planificacion planificacion_actual;
extern uint32_t contador_query;
extern uint32_t nivel_multiprogramacion;
extern uint32_t nivel_multiprocesamiento;

// Lista de workers conectados
extern t_list* workers_conectados;

//Funciones principales
void* iniciar_planificador(void* arg);
void encolar_query(t_query* query);
t_worker* buscar_worker_disponible();
t_worker* buscar_worker_por_id(int worker_id);
void asignar_query_a_worker_disponible();
void finalizar_query_en_worker(int worker_id);

// Funciones del planificador FIFO
void encolar_query_fifo(t_query* query);
void asignar_query_fifo();

// Funciones del planificador PRIORIDADES
void encolar_query_prioridades(t_query* query);
void asignar_query_prioridades();


#endif