#ifndef MONITORES_SEM_H_
#define MONITORES_SEM_H_

#include "estructuras.h"
#include "gestor_master.h"
#include "planificadores.h"
#include <semaphore.h>

typedef enum {
    READY,
    EXEC,
    EXIT
} enum_cola;

typedef struct {
    enum_cola nombre_cola;
    t_list *lista_querys;
} t_cola_query;

typedef struct {
    t_cola_query *cola;
    pthread_mutex_t *mutex; // Mutex encapsulado
} t_monitor_cola;

// monitores
extern t_monitor_cola cola_ready;
extern t_monitor_cola cola_exec;
extern t_monitor_cola cola_exit;

// Lista de workers conectados
extern t_list *workers_conectados;

// Semáforos contadores para planificación
extern sem_t *contador_prioridades;         // Semaforo para controlar replanificación
extern sem_t *contador_queries_pendientes;  // Nueva query disponible para planificar
extern sem_t *contador_workers_disponibles; // Worker libre disponible

extern pthread_mutex_t mutex_contador_query;           // Semaforo para el contador
extern pthread_mutex_t mutex_nivel_multiprogramacion;  // Semaforo para el nivel de multiprogramacion
extern pthread_mutex_t mutex_nivel_multiprocesamiento; // Semaforo para el nivel de multiprocesamiento
extern pthread_mutex_t mutex_workers_conectados;       // Mutex para proteger la lista de workers

// Funciones del monitor
void inicializar_monitores();
void inicializar_monitor();
void monitor_push(t_monitor_cola *monitor, t_query *query);
t_query *monitor_pop(t_monitor_cola *monitor);
t_query *monitor_peek(t_monitor_cola *monitor);
t_query *buscar_y_remover_query_por_id(t_monitor_cola *monitor, uint32_t query_id);
t_query *buscar_query_por_id_en_cola(t_monitor_cola *monitor, uint32_t query_id);
int monitor_size(t_monitor_cola *monitor);
void monitor_destroy(t_monitor_cola *monitor);
void monitor_ordenar_por_prioridad(t_monitor_cola *monitor);
bool comparar_prioridad(void* query1, void* query2);

// Semaforos
void inicializar_semaforos();
void destruir_semaforos_planificacion();

// Funciones variables globales
/*
uint32_t aumentarNivelMultiprogramacion();
uint32_t disminuirNivelMultiprogramacion();
uint32_t aumentarNivelMultiprocesamiento();
uint32_t disminuirNivelMultiprocesamiento();
*/

uint32_t generar_query_id();

// Funciones para manejar workers conectados
void agregar_worker_conectado(t_worker *worker);
void eliminar_worker_conectado(t_worker *worker);
uint32_t cantidad_workers_conectados();

#endif