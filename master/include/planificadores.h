#ifndef PLANIFICADORES_H_
#define PLANIFICADORES_H_

#include "gestor_master.h"
#include "estructuras.h"
#include "monitores_sem.h"


//extern tipo_planificacion planificacion_actual;
extern uint32_t contador_query;
extern uint32_t nivel_multiprogramacion;
extern uint32_t nivel_multiprocesamiento;

//Funciones principales
void* hilo_planificadorFIFO(void* arg);
void* hilo_planificadorPRIORIDADES(void* arg);
void encolar_query(t_query* query);
t_worker* buscar_worker_disponible();
t_worker* buscar_worker_por_id(int worker_id);
void finalizar_query_en_worker(int worker_id);

// Funciones del planificador FIFO
void encolar_query_fifo(t_query* query);
void asignar_query_fifo();
void ejecutar_query_en_worker(t_worker* worker, t_query* query);
void enviar_query_a_worker(t_worker* worker, t_query* query);

// Funciones del planificador PRIORIDADES  
void encolar_query_prioridades(t_query* query);
void replanificar_prioridades();
t_worker* buscar_worker_para_desalojar(int prioridad_nueva_query);
void desalojar_query_en_worker(t_worker* worker, uint32_t pc_actual);

// Funciones de aging
void* hilo_aging(void* arg);
void aplicar_aging_a_cola_ready();
bool debe_aplicar_aging(t_query* query);
void aplicar_aging_a_query(t_query* query);
void procesar_query_desalojada(t_worker* worker, t_paquete* paquete);


#endif