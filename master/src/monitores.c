#include "../include/monitores.h"

t_monitor_cola monitor_ready;
t_monitor_cola monitor_exec;
t_monitor_cola monitor_exit;

void inicializar_monitor(t_monitor_cola *monitor, nombre_cola tipo) {
    // Alocar memoria para la cola
    monitor->cola = malloc(sizeof(t_cola_query));
    monitor->cola->nombre_cola = tipo;
    monitor->cola->lista_querys = list_create();

    monitor->mutex = malloc(sizeof(pthread_mutex_t));
    pthread_mutex_init(monitor->mutex, NULL);
}

void inicializar_monitores(void) {
    inicializar_monitor(&monitor_ready, READY);
    inicializar_monitor(&monitor_exec, EXEC);
    inicializar_monitor(&monitor_exit, EXIT);
}

