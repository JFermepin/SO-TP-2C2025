#ifndef ESTRUCTURAS_H_
#define ESTRUCTURAS_H_
#include "gestor_master.h"
#include <commons/temporal.h>

typedef struct {

    uint32_t id;
    uint32_t pc;
    int prioridad_original;
    int prioridad;
    char *archivo_query;
    int fd_query_control;
    bool fue_desalojada;
    // commons library
    t_temporal *tiempo_llegada_ready;    // Momento que llegó a READY
    t_temporal *tiempo_ultimo_aging;     // Última vez que se aplicó aging
    t_temporal *tiempo_inicio_ejecucion; // Cuándo empezó a ejecutar
    t_temporal *tiempo_fin_ejecucion;    // Cuándo terminó de ejecutar

    int worker_id;

} t_query;

typedef struct {
    int worker_id;
    int fd_worker;
    bool ocupado;
    uint32_t query_actual_id;   // ID de query ejecutando
    int prioridad_query_actual; // Para comparar en desalojo
    bool desalojo_pendiente;
    pthread_mutex_t mutex_interno; // Mutex para proteger datos del worker
} t_worker;

#endif