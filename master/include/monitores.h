#include "gestor_master.h"
#include "planificadores.h"

typedef enum{
    READY,
    EXEC,
    EXIT
}nombre_cola;

typedef struct {
    nombre_cola nombre_cola;
    t_list *lista_querys;
} t_cola_query;

typedef struct {
    t_cola_query* cola;
    pthread_mutex_t* mutex; // Mutex encapsulado
} t_monitor_cola;

//monitores
extern t_monitor_cola monitor_ready;
extern t_monitor_cola monitor_exec;
extern t_monitor_cola monitor_exit;

// Funciones del monitor
void inicializar_monitores();
void inicializar_monitor();
void monitor_push(t_monitor_cola *monitor, void *query);
void *monitor_pop(t_monitor_cola *monitor);
void monitor_destroy(t_monitor_cola *monitor);