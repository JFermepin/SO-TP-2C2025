#include "../include/planificadores.h"
#include "../include/comunicacion.h"
#include "../include/monitores_sem.h"
#include "../include/estructuras.h"

// tipo_planificacion planificacion_actual = NULL;
uint32_t contador_query = 0;
uint32_t nivel_multiprogramacion = 0;
uint32_t nivel_multiprocesamiento = 0;

// ============ HILO PLANIFICADOR SIN ESPERA ACTIVA ============

void *hilo_planificadorFIFO(void *arg) {
    log_info(logger_master, "Hilo planificador FIFO iniciado - esperando eventos");

    while(true) {
        log_trace(logger_master, "Planificador esperando nueva query o worker disponible...");
        // Esperar hasta que haya al menos una query pendiente
        sem_wait(contador_queries_pendientes);
        // Esperar hasta que haya al menos un worker disponible
        sem_wait(contador_workers_disponibles);

        log_trace(logger_master, "Planificador activado - asignando query a worker");

        // Los semáforos garantizan que hay query y worker disponibles
        asignar_query_fifo();
    }

    return NULL;
}

void *hilo_planificadorPRIORIDADES(void *arg) {
    log_info(logger_master, "Hilo planificador PRIORIDADES iniciado - esperando eventos");

    while(true) {
        log_trace(logger_master, "Planificador esperando evento de replanificación...");

        sem_wait(contador_prioridades); // espera un suceso para replanificar

        log_trace(logger_master, "Planificador activado - evaluando asignaciones");

        // Asignar queries según prioridad (maneja disponibilidad internamente)
        replanificar_prioridades();
    }

    return NULL;
}

// Buscar worker disponible (común a todos los algoritmos)
t_worker *buscar_worker_disponible() {
    t_worker *worker_encontrado = NULL;
    pthread_mutex_lock(&mutex_workers_conectados);
    for(int i = 0; i < list_size(workers_conectados); i++) {
        t_worker *worker = (t_worker *)list_get(workers_conectados, i);
        pthread_mutex_lock(&worker->mutex_interno);
        if(!worker->ocupado) {
            worker_encontrado = worker;
            pthread_mutex_unlock(&worker->mutex_interno);
            break;
        }
        pthread_mutex_unlock(&worker->mutex_interno);
    }
    pthread_mutex_unlock(&mutex_workers_conectados);
    return worker_encontrado;
}

t_worker *buscar_worker_por_id(int worker_id) {
    t_worker *worker_encontrado = NULL;
    pthread_mutex_lock(&mutex_workers_conectados);
    for(int i = 0; i < list_size(workers_conectados); i++) {
        t_worker *worker = (t_worker *)list_get(workers_conectados, i);
        if(worker->worker_id == worker_id) {
            worker_encontrado = worker;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_workers_conectados);
    return worker_encontrado;
}

// Encolar query en cola READY
void encolar_query(t_query *query) {
    // Establecer timestamp de llegada a READY
    if(query->tiempo_llegada_ready != NULL) {
        temporal_destroy(query->tiempo_llegada_ready);
    }
    query->tiempo_llegada_ready = temporal_create();

    // Encolar según algoritmo de planificación
    if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        encolar_query_fifo(query);
    } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        encolar_query_prioridades(query);
    } else {
        log_error(logger_master, "Algoritmo de planificación no reconocido: %s", ALGORITMO_PLANIFICACION);
        // Por defecto usar FIFO
        encolar_query_fifo(query);
    }

    log_trace(logger_master, "Query %d encolada en READY usando algoritmo %s",
              query->id, ALGORITMO_PLANIFICACION);
}

void encolar_query_fifo(t_query *query) {
    // Agregar a cola READY (al final para FIFO)
    monitor_push(&cola_ready, query);

    log_info(logger_master, "Query %d encolada en READY (FIFO). Total en cola: %d",
             query->id, monitor_size(&cola_ready));

    // Señalar que hay query disponible
    sem_post(contador_queries_pendientes);
}

// TODO
void encolar_query_prioridades(t_query *query) {
    // Agregar a cola READY
    monitor_push(&cola_ready, query);

    // Ordenar por prioridad después de agregar
    monitor_ordenar_por_prioridad(&cola_ready);

    // Señalar que hay query disponible
    sem_post(contador_prioridades);

    log_info(logger_master, "Query %d encolada en READY (PRIORIDADES). Total en cola: %d",
             query->id, monitor_size(&cola_ready));
}

void asignar_query_fifo() {

    t_query *query = monitor_pop(&cola_ready);
    if(query == NULL) {
        log_warning(logger_master, "No hay query en READY - señalización incorrecta");
        return;
    }

    t_worker *worker = buscar_worker_disponible();
    if(worker == NULL) {
        log_warning(logger_master, "No hay worker disponible para query %d", query->id);
        // Devolver query a la cola
        monitor_push(&cola_ready, query);
        // Recuperar el semáforo de queries pendientes
        sem_post(contador_queries_pendientes);
        return;
    }

    ejecutar_query_en_worker(worker, query);
}

// PRIORIDADES: Replanifica según prioridades, puede desalojar si es necesario
void replanificar_prioridades() {
    // Si no hay queries pendientes, salir
    while(monitor_size(&cola_ready) == 0) {
        return;
    }

    pthread_mutex_lock(cola_ready.mutex);
    // Obtener la query de mayor prioridad (primera en cola ordenada)
    list_sort(cola_ready.cola->lista_querys, comparar_prioridad);

    // Peek: obtener la primera query sin removerla (función protegida por mutex)
    t_query *query_ready = monitor_peek(&cola_ready);
    if(query_ready == NULL) {
        pthread_mutex_unlock(cola_ready.mutex);
        return;
    }

    int prioridad_query_candidata = query_ready->prioridad;
    int id_query_candidata = query_ready->id;

    pthread_mutex_unlock(cola_ready.mutex);
    // Buscar worker disponible
    t_worker *worker = buscar_worker_disponible();
    if(worker != NULL) {
        // Hay worker libre, asignar inmediatamente
        t_query *query = monitor_pop(&cola_ready);

        if(query != NULL) {
            ejecutar_query_en_worker(worker, query);
        }
        return;
    }

    // No hay workers libres, verificar si puede desalojar
    t_worker *worker_a_desalojar = buscar_worker_para_desalojar(prioridad_query_candidata);

    if(worker_a_desalojar != NULL) {
        pthread_mutex_lock(&worker_a_desalojar->mutex_interno);
        int id_query_actual_worker = worker_a_desalojar->query_actual_id;
        int worker_id = worker_a_desalojar->worker_id;
        pthread_mutex_unlock(&worker_a_desalojar->mutex_interno);

        log_trace(logger_master, "Se desaloja la Query %d del Worker %d por mayor prioridad de Query %d",
                  id_query_actual_worker, worker_id, id_query_candidata);

        enviar_desalojo_a_worker(worker_a_desalojar, id_query_actual_worker);
        // NOTA: El worker seguirá ocupado hasta que responda con QUERY_DESALOJADA
        // En ese momento se asignará la nueva query en procesar_query_desalojada()
    } else {
        log_trace(logger_master, "No se puede desalojar. Query %d debe esperar", query_ready->id);
    }
}

void ejecutar_query_en_worker(t_worker *worker, t_query *query) {
    
    pthread_mutex_lock(&worker->mutex_interno);
    // Establecer timestamp de inicio de ejecución
    if(query->tiempo_inicio_ejecucion != NULL) {
        temporal_destroy(query->tiempo_inicio_ejecucion);
    }
    query->tiempo_inicio_ejecucion = temporal_create();

    // Asignar worker a la query
    worker->ocupado = true;
    worker->query_actual_id = query->id;
    worker->prioridad_query_actual = query->prioridad;
    query->worker_id = worker->worker_id;

    pthread_mutex_unlock(&worker->mutex_interno);
    // Mover query a cola EXEC
    monitor_push(&cola_exec, query);
    // Enviar query al worker
    enviar_query_a_worker(worker, query);
}

void finalizar_query_en_worker(int worker_id) {
    // Buscar el worker
    t_worker *worker = buscar_worker_por_id(worker_id);

    if(worker == NULL) {
        log_error(logger_master, "Worker %d no encontrado", worker_id);
        return;
    }
    //Protejo el acceso a la estructura del worker
    pthread_mutex_lock(&worker->mutex_interno);

    if(!worker->ocupado) {
        log_warning(logger_master, "Worker %d no tiene query asignada", worker_id);
        return;
    }

    uint32_t query_id = worker->query_actual_id;
    t_query *query_finalizada = buscar_y_remover_query_por_id(&cola_exec, query_id);

    if(query_finalizada == NULL) {
        log_error(logger_master, "No se encontró la Query %d en cola EXEC", query_id);
        return;
    }
    // Establecer timestamp de finalización
    if(query_finalizada->tiempo_fin_ejecucion != NULL) {
        temporal_destroy(query_finalizada->tiempo_fin_ejecucion);
    }
    query_finalizada->tiempo_fin_ejecucion = temporal_create();
    // Mover query a cola EXIT
    monitor_push(&cola_exit, query_finalizada);
    // Liberar el worker (ya lo tenemos declarado arriba)
    worker->ocupado = false;
    worker->query_actual_id = -1;
    worker->prioridad_query_actual = -1;
    worker->desalojo_pendiente = false;

    pthread_mutex_unlock(&worker->mutex_interno);

    // Señalar que hay un worker disponible
    if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0)
        sem_post(contador_workers_disponibles);
    if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0)
        sem_post(contador_prioridades);
}

// Buscar worker que se pueda desalojar (menor prioridad)
t_worker *buscar_worker_para_desalojar(int prioridad_nueva_query) {
    t_worker *candidato = NULL;
    int peor_prioridad = -1; // Inicializar con -1 (mejor que cualquier prioridad válida)

    pthread_mutex_lock(&mutex_workers_conectados);

    for(int i = 0; i < list_size(workers_conectados); i++) {
        t_worker *worker = (t_worker *)list_get(workers_conectados, i);
        //Protejo el acceso a la estructura del worker
        pthread_mutex_lock(&worker->mutex_interno); 
        // Desalojar si el worker tiene PEOR prioridad (número mayor) que la nueva query
        // Y si es la peor prioridad encontrada hasta ahora
        if(worker->ocupado &&
           !worker->desalojo_pendiente &&
           worker->prioridad_query_actual > prioridad_nueva_query &&
           worker->prioridad_query_actual > peor_prioridad) {
            peor_prioridad = worker->prioridad_query_actual;
            candidato = worker;
        }
        pthread_mutex_unlock(&worker->mutex_interno);
    }

    pthread_mutex_unlock(&mutex_workers_conectados);
    return candidato;
}

void desalojar_query_en_worker(t_worker *worker, uint32_t pc_actual) {
    // Buscar la query en EXEC
    pthread_mutex_lock(&worker->mutex_interno);
    int query_id_a_buscar = worker->query_actual_id;
    pthread_mutex_unlock(&worker->mutex_interno);

    t_query *query_desalojada = buscar_y_remover_query_por_id(&cola_exec, query_id_a_buscar);
    if (query_desalojada == NULL) {
        log_error(logger_master, "Intento de desalojar query %d pero ya no está en EXEC (probablemente finalizó)", query_id_a_buscar);
        return; 
    }
    // Si no esta conectado el Query Control, finalizar directamente
    if(query_desalojada->fd_query_control == -1) {
        
        pthread_mutex_lock(&worker->mutex_interno);
        worker->ocupado = false;
        worker->query_actual_id = -1;
        worker->prioridad_query_actual = -1;
        pthread_mutex_unlock(&worker->mutex_interno);

            // Señalizar al planificador que hay worker disponible
        if(strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
                sem_post(contador_workers_disponibles);
         } else if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
                sem_post(contador_prioridades);
        }
        
        monitor_push(&cola_exit, query_desalojada);
        log_info(logger_master, "## Se desaloja la Query %d (%d) del Worker %d - Motivo: DESCONEXION DEL QUERY CONTROL", query_desalojada->id, query_desalojada->prioridad, worker->worker_id);
        return;
    }

    query_desalojada->fue_desalojada = true;
    query_desalojada->pc = pc_actual;
    if(query_desalojada->tiempo_llegada_ready != NULL) {
        temporal_destroy(query_desalojada->tiempo_llegada_ready);
    }
    query_desalojada->tiempo_llegada_ready = temporal_create();

    monitor_push(&cola_ready, query_desalojada);
    log_info(logger_master, "## Se desaloja la Query %d (%d) del Worker %d - Motivo: PRIORIDAD", query_desalojada->id, query_desalojada->prioridad, worker->worker_id);
}

// Logica de AGING
void aplicar_aging_a_cola_ready() {
    pthread_mutex_lock(cola_ready.mutex);
    bool hubo_cambios = false;

    for(int i = 0; i < list_size(cola_ready.cola->lista_querys); i++) {
        t_query *query = (t_query *)list_get(cola_ready.cola->lista_querys, i);

        // Verificar si debe aplicarse aging a esta query
        if(debe_aplicar_aging(query)) {
            aplicar_aging_a_query(query);
            hubo_cambios = true;
        }
    }

    if(hubo_cambios) {
        // Reordenar cola READY después de aplicar aging
        list_sort(cola_ready.cola->lista_querys, comparar_prioridad);

        // Señalizar al planificador de prioridades
        sem_post(contador_prioridades);

        log_trace(logger_master, "Aging aplicado - cola READY reordenada");
    }

    pthread_mutex_unlock(cola_ready.mutex);
}

// Verificar si una query necesita aging
bool debe_aplicar_aging(t_query *query) {
    if(query->tiempo_ultimo_aging == NULL) {
        // Primera vez - inicializar timestamp
        query->tiempo_ultimo_aging = temporal_create();
        return false;
    }

    // Calcular tiempo transcurrido desde último aging
    int tiempo_transcurrido = temporal_gettime(query->tiempo_ultimo_aging);
    int tiempo_aging_ms = atoi(TIEMPO_AGING);

    return tiempo_transcurrido >= tiempo_aging_ms;
}

// Aplicar aging a una query específica
void aplicar_aging_a_query(t_query *query) {
    // Reducir prioridad en 1 (mínimo 0)
    if(query->prioridad > 0) {
        query->prioridad -= 1;
        log_info(logger_master, "## %d Cambio de prioridad: %d - %d",
                 query->id, query->prioridad + 1, query->prioridad);
        // Actualizar timestamp del último aging
        temporal_destroy(query->tiempo_ultimo_aging);
        query->tiempo_ultimo_aging = temporal_create();
    } else {
        // Ya está en prioridad máxima (0), solo actualizar timestamp
        temporal_destroy(query->tiempo_ultimo_aging);
        query->tiempo_ultimo_aging = temporal_create();
    }
}

// Hilo de aging que se ejecuta periódicamente
void *hilo_aging(void *arg) {
    int tiempo_aging_ms = atoi(TIEMPO_AGING);
    while(true) {
        // Dormir por el intervalo configurado
        usleep(tiempo_aging_ms * 1000); // usleep usa microsegundos

        // Aplicar aging si hay queries en READY
        if(monitor_size(&cola_ready) > 0) {
            aplicar_aging_a_cola_ready();
        }
    }
    return NULL;
}
