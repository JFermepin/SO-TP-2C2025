#include "../include/planificadores.h"
#include "../include/monitores_sem.h"

//tipo_planificacion planificacion_actual = NULL;
uint32_t contador_query = 0;
uint32_t nivel_multiprogramacion = 0;
uint32_t nivel_multiprocesamiento = 0;

t_list* workers_conectados;

void* iniciar_planificador(void* arg) {
    log_trace(logger_master, "Hilo planificador iniciado");
    
    while (true) {
        // Verificar si hay queries esperando y workers disponibles
        if (monitor_size(&cola_ready) > 0) {
            asignar_query_a_worker_disponible();
        }
        
        // Verificar aging (para algoritmo de prioridades)
        if (strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
            aplicar_aging_si_corresponde();
        }
        
        // Dormir un poco para no consumir CPU innecesariamente
        usleep(100000); // 100ms
    }
    
    return NULL;
}

// Buscar worker disponible (común a todos los algoritmos)
t_worker* buscar_worker_disponible() {
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* worker = (t_worker*)list_get(workers_conectados, i);
        if (!worker->ocupado) {
            return worker;
        }
    }
    return NULL;
}

t_worker* buscar_worker_por_id(int worker_id) {
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* worker = (t_worker*)list_get(workers_conectados, i);
        if (worker->worker_id == worker_id) {
            return worker;
        }
    }
    return NULL;
}

// Encolar query en cola READY 
void encolar_query(t_query* query) {
    // Establecer timestamp de llegada a READY
    if (query->tiempo_llegada_ready != NULL) {
        temporal_destroy(query->tiempo_llegada_ready);
    }
    query->tiempo_llegada_ready = temporal_create();
    
    // Encolar según algoritmo de planificación
    if (strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        encolar_query_fifo(query);
    } else if (strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        encolar_query_prioridades(query);
    } else {
        log_error(logger_master, "Algoritmo de planificación no reconocido: %s", ALGORITMO_PLANIFICACION);
        // Por defecto usar FIFO
        encolar_query_fifo(query);
    }
    
    log_trace(logger_master, "Query %d encolada en READY usando algoritmo %s", 
             query->id, ALGORITMO_PLANIFICACION);
}

void encolar_query_fifo(t_query* query) {
    // Agregar a cola READY (al final para FIFO)
    monitor_push(&cola_ready, query);
    
    log_info(logger_master, "Query %d encolada en READY (FIFO). Total en cola: %d", 
             query->id, monitor_size(&cola_ready));
    
    // Intentar asignar inmediatamente si hay worker disponible
    asignar_query_a_worker_disponible();
}

// TODO
void encolar_query_prioridades(t_query* query) {
    // Agregar a cola READY
    monitor_push(&cola_ready, query);
    
    // Ordenar por prioridad después de agregar
    monitor_ordenar_por_prioridad(&cola_ready);
    
    log_info(logger_master, "Query %d encolada en READY (PRIORIDADES). Total en cola: %d", 
             query->id, monitor_size(&cola_ready));
    
    // Intentar asignar inmediatamente si hay worker disponible
    asignar_query_a_worker_disponible();
}

// Función principal para asignar query según algoritmo
void asignar_query_a_worker_disponible() {
    if (strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        asignar_query_fifo();
    } else if (strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        asignar_query_prioridades();
    } else {
        log_error(logger_master, "Algoritmo de planificación no reconocido: %s", ALGORITMO_PLANIFICACION);
        // Por defecto usar FIFO
        asignar_query_fifo();
    }
}

void asignar_query_fifo() {
    if (monitor_size(&cola_ready) == 0) {
        return;
    }

    t_worker* worker = buscar_worker_disponible();
    if (worker == NULL) {
        log_trace(logger_master, "No hay workers disponibles. Queries en espera: %d", 
                  monitor_size(&cola_ready));
        return;
    }
    // Tomar la primera query de la cola READY (FIFO)
    t_query* query = monitor_pop(&cola_ready);
    if (query == NULL) {
        return;
    }
    
    ejecutar_query_en_worker(worker, query);
}

// PRIORIDADES: Puede desalojar si es necesario
void asignar_query_prioridades() {
    // Si no hay queries pendientes, salir
    if (monitor_size(&cola_ready) == 0) {
        return;
    }
    
    // Obtener la query de mayor prioridad (primera en cola ordenada)
    t_query* query_ready = (t_query*)list_get(cola_ready.cola->lista_querys, 0);
    if (query_ready == NULL) {
        return;
    }
    
    // Buscar worker disponible
    t_worker* worker = buscar_worker_disponible();
    if (worker != NULL) {
        // Hay worker libre, asignar normalmente
        t_query* query = monitor_pop(&cola_ready);
        ejecutar_query_en_worker(worker, query);
        return;
    }
    
    // No hay workers libres, verificar si puede desalojar
    t_worker* worker_a_desalojar = buscar_worker_para_desalojar(query_ready->prioridad);
    if (worker_a_desalojar != NULL) {
        log_info(logger_master, "Desalojando Query %d (prioridad %d) para ejecutar Query %d (prioridad %d)", 
                 worker_a_desalojar->query_actual_id, worker_a_desalojar->prioridad_query_actual,
                 query_ready->id, query_ready->prioridad);
        
        desalojar_worker(worker_a_desalojar);
        
        // Asignar la nueva query
        t_query* query = monitor_pop(&cola_ready);
        ejecutar_query_en_worker(worker_a_desalojar, query);
    } else {
        log_debug(logger_master, "No se puede desalojar. Query %d debe esperar", query_ready->id);
    }
}

void ejecutar_query_en_worker(t_worker* worker, t_query* query) {
    // Establecer timestamp de inicio de ejecución
    if (query->tiempo_inicio_ejecucion != NULL) {
        temporal_destroy(query->tiempo_inicio_ejecucion);
    }
    query->tiempo_inicio_ejecucion = temporal_create();
    
    // Asignar worker a la query
    worker->ocupado = true;
    worker->query_actual_id = query->id;
    worker->prioridad_query_actual = query->prioridad;
    query->worker_id = worker->worker_id;
    
    // Mover query a cola EXEC
    monitor_push(&cola_exec, query);
    
    log_info(logger_master, "Query %d ejecutándose en Worker %d", query->id, worker->worker_id);
    
    // TODO: Enviar query al worker
    // enviar_query_a_worker(worker, query);
}

void finalizar_query_en_worker(int worker_id) {
    // Buscar el worker
    t_worker* worker = buscar_worker_por_id(worker_id);
    
    if (worker == NULL) {
        log_error(logger_master, "Worker %d no encontrado", worker_id);
        return;
    }
    
    if (!worker->ocupado) {
        log_warning(logger_master, "Worker %d no tiene query asignada", worker_id);
        return;
    }
    
    uint32_t query_id = worker->query_actual_id;
    log_trace(logger_master, "Finalizando Query %d del Worker %d", query_id, worker_id);
    
    // Buscar y remover la query de la cola EXEC
    t_query* query_finalizada = buscar_y_remover_query_por_id(&cola_exec, query_id);
    
    if (query_finalizada == NULL) {
        log_error(logger_master, "No se encontró la Query %d en cola EXEC", query_id);
        return;
    }
    
    // Establecer timestamp de finalización
    if (query_finalizada->tiempo_fin_ejecucion != NULL) {
        temporal_destroy(query_finalizada->tiempo_fin_ejecucion);
    }
    query_finalizada->tiempo_fin_ejecucion = temporal_create();
    
    // Mover query a cola EXIT
    monitor_push(&cola_exit, query_finalizada);
    
    // Liberar el worker
    t_worker* worker = buscar_worker_por_id(worker_id);
    if (worker != NULL) {
        worker->ocupado = false;
        worker->query_actual_id = 0;
        worker->prioridad_query_actual = 0;
    }
    
    // Calcular tiempo de ejecución para logging
    long tiempo_ejecucion = temporal_gettime(query_finalizada->tiempo_fin_ejecucion) - 
                           temporal_gettime(query_finalizada->tiempo_inicio_ejecucion);
    
    log_trace(logger_master, "Query %d finalizada correctamente. Tiempo de ejecución: %ld ms", 
             query_id, tiempo_ejecucion);
    
    // TODO: Notificar al Query Control que la query finalizó
    // notificar_finalizacion_query_control(query_finalizada);
    // Intentar asignar siguiente query
    asignar_query_a_worker_disponible();
    // Decrementar nivel de multiprocesamiento
    disminuirNivelMultiprocesamiento();
}
