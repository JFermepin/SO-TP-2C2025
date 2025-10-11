#include "../include/planificadores.h"
#include "../include/monitores_sem.h"

//tipo_planificacion planificacion_actual = NULL;
uint32_t contador_query = 0;
uint32_t nivel_multiprogramacion = 0;
uint32_t nivel_multiprocesamiento = 0;

t_list* workers_conectados;

// ============ HILO PLANIFICADOR SIN ESPERA ACTIVA ============

void* hilo_planificador(void* arg) {
    log_info(logger_master, "Hilo planificador iniciado - esperando eventos");
    
    while (true) {
        log_trace(logger_master, "Planificador esperando nueva query o worker disponible...");
        
        // Esperar hasta que haya al menos una query pendiente
        sem_wait(contador_queries_pendientes);
        
        // Esperar hasta que haya al menos un worker disponible  
        sem_wait(contador_workers_disponibles);
        
        log_debug(logger_master, "Planificador activado - hay query y worker disponibles");
        
        // Verificar que realmente hay queries y workers
        if (monitor_size(&cola_ready) > 0) {
            t_worker* worker = buscar_worker_disponible();
            if (worker != NULL) {
                log_info(logger_master, "Planificador asignando query a worker disponible");
                asignar_query_a_worker_disponible();
            } else {
                // No hay worker realmente disponible, volver a señalar
                log_warning(logger_master, "Falsa alarma - no hay worker disponible");
                sem_post(contador_queries_pendientes); // Devolver señal
            }
        } else {
            // No hay queries realmente disponibles, volver a señalar
            log_warning(logger_master, "Falsa alarma - no hay queries disponibles");
            sem_post(contador_workers_disponibles); // Devolver señal
        }
    }
    
    return NULL;
}

// Buscar worker disponible (común a todos los algoritmos)
t_worker* buscar_worker_disponible() {
    t_worker* worker_encontrado = NULL;
    pthread_mutex_lock(&mutex_workers_conectados);
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* worker = (t_worker*)list_get(workers_conectados, i);
        if (!worker->ocupado) {
            worker_encontrado = worker;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_workers_conectados);
    return worker_encontrado;
}

t_worker* buscar_worker_por_id(int worker_id) {
    t_worker* worker_encontrado = NULL;
    pthread_mutex_lock(&mutex_workers_conectados);
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* worker = (t_worker*)list_get(workers_conectados, i);
        if (worker->worker_id == worker_id) {
            worker_encontrado = worker;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_workers_conectados);
    return worker_encontrado;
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
    
    // Señalar que hay query disponible
    sem_post(contador_queries_pendientes);
    
    // Intentar asignar inmediatamente si hay worker disponible
    asignar_query_a_worker_disponible();
}

// TODO
void encolar_query_prioridades(t_query* query) {
    // Agregar a cola READY
    monitor_push(&cola_ready, query);
    
    // Ordenar por prioridad después de agregar
    monitor_ordenar_por_prioridad(&cola_ready);
    
    // Señalar que hay query disponible
    sem_post(contador_queries_pendientes);
    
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
    
    log_info(logger_master, "Enviando Query %d al Worker %d (PC: %d, archivo: %s)", 
             query->id, worker->worker_id, query->pc, query->path_archivo);
    
    // Enviar query al worker
    enviar_query_a_worker(worker, query);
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
    // Liberar el worker (ya lo tenemos declarado arriba)
    worker->ocupado = false;
    worker->query_actual_id = 0;
    worker->prioridad_query_actual = 0;
    
    // Señalar que hay un worker disponible
    sem_post(contador_workers_disponibles);
}

// Función temporal para aging (implementar después)
void aplicar_aging_si_corresponde() {
    // TODO: Implementar aging para algoritmo de prioridades
}

// Buscar worker que se pueda desalojar (menor prioridad)
t_worker* buscar_worker_para_desalojar(int prioridad_nueva_query) {
    t_worker* candidato = NULL;
    int menor_prioridad = prioridad_nueva_query; // Solo desalojar si tiene menor prioridad
    
    pthread_mutex_lock(&mutex_workers_conectados);
    
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* worker = (t_worker*)list_get(workers_conectados, i);
        if (worker->ocupado && worker->prioridad_query_actual > menor_prioridad) {
            menor_prioridad = worker->prioridad_query_actual;
            candidato = worker;
        }
    }
    
    pthread_mutex_unlock(&mutex_workers_conectados);
    return candidato;
}

// Desalojar worker (mover query de EXEC a READY)
void desalojar_worker(t_worker* worker) {
    // Buscar la query en EXEC
    t_query* query_desalojada = buscar_y_remover_query_por_id(&cola_exec, worker->query_actual_id);
    
    if (query_desalojada != NULL) {
        query_desalojada->fue_desalojada = true;
        
        // Volver a encolar en READY
        monitor_push(&cola_ready, query_desalojada);
        
        // Señalar que hay query disponible
        sem_post(contador_queries_pendientes);
        if (strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
            monitor_ordenar_por_prioridad(&cola_ready);
        }
        
        log_info(logger_master, "Query %d desalojada del Worker %d", 
                 worker->query_actual_id, worker->worker_id);
    }
    
    // Liberar worker
    worker->ocupado = false;
    worker->query_actual_id = 0;
    worker->prioridad_query_actual = 0;
}

// Procesar query desalojada desde worker
void procesar_query_desalojada(t_worker* worker, t_paquete* paquete) {
    log_info(logger_master, "Query %d desalojada del Worker %d", worker->query_actual_id, worker->worker_id);
    
    // Desalojar el worker (mover query de EXEC a READY)
    desalojar_worker(worker);
    
    // El worker queda disponible pero la query vuelve a READY
    // Ya se envió señal en desalojar_worker()
}

