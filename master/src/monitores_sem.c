#include "../include/monitores_sem.h"

t_list* workers_conectados;

pthread_mutex_t mutex_contador_query; 
pthread_mutex_t mutex_nivel_multiprogramacion;
pthread_mutex_t mutex_nivel_multiprocesamiento;
pthread_mutex_t mutex_workers_conectados;

// Semáforos contadores para planificación
sem_t* contador_prioridades;
sem_t* contador_queries_pendientes;
sem_t* contador_workers_disponibles;

t_monitor_cola cola_ready;
t_monitor_cola cola_exec;
t_monitor_cola cola_exit;

void inicializar_semaforos(){
    pthread_mutex_init(&mutex_contador_query, NULL);
    pthread_mutex_init(&mutex_nivel_multiprocesamiento, NULL);
    pthread_mutex_init(&mutex_nivel_multiprogramacion, NULL);
    pthread_mutex_init(&mutex_workers_conectados, NULL);
    
    // Inicializar semáforos contadores para planificación
    contador_prioridades = malloc(sizeof(sem_t));
    contador_queries_pendientes = malloc(sizeof(sem_t));
    contador_workers_disponibles = malloc(sizeof(sem_t));
    
    // Valor inicial 0 - no hay queries ni workers al inicio
    sem_init(contador_prioridades, 0, 0);
    sem_init(contador_queries_pendientes, 0, 0);
    sem_init(contador_workers_disponibles, 0, 0);
    
    log_info(logger_master, "Semáforos contadores inicializados para planificación");
}

void inicializar_monitor(t_monitor_cola *monitor, enum_cola tipo) {
    // Alocar memoria para la cola
    monitor->cola = malloc(sizeof(t_cola_query));
    monitor->cola->nombre_cola = tipo;
    monitor->cola->lista_querys = list_create();

    monitor->mutex = malloc(sizeof(pthread_mutex_t));
    pthread_mutex_init(monitor->mutex, NULL);
}

void inicializar_monitores(void) {
    inicializar_monitor(&cola_ready, READY);
    inicializar_monitor(&cola_exec, EXEC);
    inicializar_monitor(&cola_exit, EXIT);
    
    // Inicializar lista de workers conectados
    workers_conectados = list_create();
}

uint32_t cantidad_workers_conectados() {
    pthread_mutex_lock(&mutex_workers_conectados);
    uint32_t cantidad = list_size(workers_conectados);
    pthread_mutex_unlock(&mutex_workers_conectados);
    return cantidad;
}

void agregar_worker_conectado(t_worker* worker) {
    pthread_mutex_lock(&mutex_workers_conectados);
    list_add(workers_conectados, worker);
    pthread_mutex_unlock(&mutex_workers_conectados);
}

void eliminar_worker_conectado(t_worker* worker_a_eliminar) {
    pthread_mutex_lock(&mutex_workers_conectados);
    
    // Buscar y eliminar el worker por ID
    for (int i = 0; i < list_size(workers_conectados); i++) {
        t_worker* worker = (t_worker*)list_get(workers_conectados, i);
        if (worker->worker_id == worker_a_eliminar->worker_id) {
            list_remove(workers_conectados, i);
            break;
        }
    }
    
    pthread_mutex_unlock(&mutex_workers_conectados);
}

uint32_t aumentarNivelMultiprogramacion() {
    pthread_mutex_lock(&mutex_nivel_multiprogramacion);
    uint32_t nuevo_nivel_multiprogramacion = nivel_multiprogramacion ++;
    pthread_mutex_unlock(&mutex_nivel_multiprogramacion);
    return nuevo_nivel_multiprogramacion;
}

uint32_t disminuirNivelMultiprogramacion() {
    pthread_mutex_lock(&mutex_nivel_multiprogramacion);
    uint32_t nuevo_nivel_multiprogramacion = nivel_multiprogramacion --;
    pthread_mutex_unlock(&mutex_nivel_multiprogramacion);
    return nuevo_nivel_multiprogramacion;
}

uint32_t aumentarNivelMultiprocesamiento() {
    pthread_mutex_lock(&mutex_nivel_multiprocesamiento);
    uint32_t nuevo_nivel_multiprocesamiento = nivel_multiprocesamiento ++;
    pthread_mutex_unlock(&mutex_nivel_multiprocesamiento);
    return nuevo_nivel_multiprocesamiento;
}

uint32_t disminuirNivelMultiprocesamiento() {
    pthread_mutex_lock(&mutex_nivel_multiprocesamiento);
    uint32_t nuevo_nivel_multiprocesamiento = nivel_multiprocesamiento --;
    pthread_mutex_unlock(&mutex_nivel_multiprocesamiento);
    return nuevo_nivel_multiprocesamiento;
}

uint32_t generar_query_id() {
    pthread_mutex_lock(&mutex_contador_query);
    uint32_t id = contador_query++;
    pthread_mutex_unlock(&mutex_contador_query);
    return id;
}

//Funciones de las listas
void monitor_push(t_monitor_cola *monitor, t_query *query) {
    pthread_mutex_lock(monitor->mutex);
    list_add(monitor->cola->lista_querys, query);
    pthread_mutex_unlock(monitor->mutex);
}

t_query* monitor_pop(t_monitor_cola *monitor) {
    pthread_mutex_lock(monitor->mutex);
    
    t_query *query = NULL;
    if (!list_is_empty(monitor->cola->lista_querys)) {
        query = (t_query*)list_remove(monitor->cola->lista_querys, 0);
    }
    
    pthread_mutex_unlock(monitor->mutex);
    return query;
}

// Obtener la primera query sin removerla 
t_query* monitor_peek(t_monitor_cola *monitor) {
    pthread_mutex_lock(monitor->mutex);
    
    t_query *query = NULL;
    if (!list_is_empty(monitor->cola->lista_querys)) {
        query = (t_query*)list_get(monitor->cola->lista_querys, 0);
    }
    
    pthread_mutex_unlock(monitor->mutex);
    return query;
}

t_query* buscar_y_remover_query_por_id(t_monitor_cola *monitor, uint32_t query_id) {
    pthread_mutex_lock(monitor->mutex);
    
    t_query* query_encontrada = NULL;
    
    for (int i = 0; i < list_size(monitor->cola->lista_querys); i++) {
        t_query* query = (t_query*)list_get(monitor->cola->lista_querys, i);
        if (query->id == query_id) {
            query_encontrada = (t_query*)list_remove(monitor->cola->lista_querys, i);
            break;
        }
    }
    
    pthread_mutex_unlock(monitor->mutex);
    return query_encontrada;
}

t_query* buscar_query_por_id_en_cola(t_monitor_cola *monitor, uint32_t query_id) {
    pthread_mutex_lock(monitor->mutex);
    
    t_query* query_encontrada = NULL;
    
    for (int i = 0; i < list_size(monitor->cola->lista_querys); i++) {
        t_query* query = (t_query*)list_get(monitor->cola->lista_querys, i);
        if (query->id == query_id) {
            query_encontrada = query;  // Solo buscar, no remover
            break;
        }
    }
    
    pthread_mutex_unlock(monitor->mutex);
    return query_encontrada;
}

int monitor_size(t_monitor_cola *monitor) {
    pthread_mutex_lock(monitor->mutex);
    int size = list_size(monitor->cola->lista_querys);
    pthread_mutex_unlock(monitor->mutex);
    return size;
}

// Función de comparación para ordenar por prioridad (0 = mayor prioridad)
bool comparar_prioridad(void* query1, void* query2) {
    t_query* q1 = (t_query*)query1;
    t_query* q2 = (t_query*)query2;
    
    // Primero comparar por prioridad numérica (menor número = mayor prioridad)
    if (q1->prioridad != q2->prioridad) {
        return q1->prioridad < q2->prioridad;
    }
    
    // Si tienen igual prioridad, la que fue desalojada tiene preferencia
    if (q1->fue_desalojada && !q2->fue_desalojada) {
        return true;  // q1 fue desalojada, q2 no -> q1 primero
    }
    if (!q1->fue_desalojada && q2->fue_desalojada) {
        return false; // q1 no fue desalojada, q2 sí -> q2 primero
    }
    
    // Ambas desalojadas o ambas nuevas, mantener orden original
    return false;
}

void monitor_ordenar_por_prioridad(t_monitor_cola *monitor) {
    pthread_mutex_lock(monitor->mutex);
    
    if (!list_is_empty(monitor->cola->lista_querys)) {
        list_sort(monitor->cola->lista_querys, comparar_prioridad);
    }
    
    pthread_mutex_unlock(monitor->mutex);
}

void monitor_destroy(t_monitor_cola *monitor) {
    if (monitor != NULL) {
        // Bloquear el mutex antes de destruir
        pthread_mutex_lock(monitor->mutex);
        
        // Destruir la lista de queries si existe
        if (monitor->cola != NULL && monitor->cola->lista_querys != NULL) {
            list_destroy(monitor->cola->lista_querys);
        }
        
        // Liberar la estructura de la cola
        if (monitor->cola != NULL) {
            free(monitor->cola);
            monitor->cola = NULL;
        }
        
        // Desbloquear y destruir el mutex
        pthread_mutex_unlock(monitor->mutex);
        pthread_mutex_destroy(monitor->mutex);
        
        // Liberar el mutex
        if (monitor->mutex != NULL) {
            free(monitor->mutex);
            monitor->mutex = NULL;
        }
    }
}

void destruir_semaforos_planificacion() {
    if (contador_prioridades != NULL) {
        sem_destroy(contador_prioridades);
        free(contador_prioridades);
        contador_prioridades = NULL;
    }
    
    if (contador_queries_pendientes != NULL) {
        sem_destroy(contador_queries_pendientes);
        free(contador_queries_pendientes);
        contador_queries_pendientes = NULL;
    }
    
    if (contador_workers_disponibles != NULL) {
        sem_destroy(contador_workers_disponibles);
        free(contador_workers_disponibles);
        contador_workers_disponibles = NULL;
    }
    
    log_info(logger_master, "Semáforos de planificación destruidos");
}