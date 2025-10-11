#include "../include/atender_query.h"
#include "../include/estructuras.h"
#include "../include/planificadores.h"

void *atender_conexion_query_control(void *query_ptr) {
    t_query *query = (t_query*)query_ptr;
    int fd = query->fd_query_control;

    log_info(logger_master, "Query Control conectado para Query %d", query->id);
    
    // Encolar la query para que empiece a ejecutarse
    encolar_query(query);
    
    // El Query Control solo recibe mensajes (lecturas y finalización)
    // Si se desconecta, este recv() retornará NULL y cancelamos la query
    char buffer[1];
    int result = recv(fd, buffer, 1, 0);
    
    if (result <= 0) {
        log_warning(logger_master, "Query Control desconectado - cancelando Query %d", query->id);
        cancelar_query(query->id);
    }

    close(fd);
    log_info(logger_master, "Conexión cerrada con Query Control de Query %d", query->id);
    return NULL;
}

// Cancelar query por desconexión
void cancelar_query(uint32_t query_id) {
    log_trace(logger_master, "Cancelando Query %d por desconexión", query_id);
    
    // Buscar en READY y cancelar
    t_query* query = buscar_y_remover_query_por_id(&cola_ready, query_id);
    if (query != NULL) {
        monitor_push(&cola_exit, query);
        log_trace(logger_master, "Query %d cancelada desde READY", query_id);
        return;
    }
    
    // Buscar en EXEC y liberar worker
    query = buscar_y_remover_query_por_id(&cola_exec, query_id);
    if (query != NULL) {
        // Liberar worker
        t_worker* worker = buscar_worker_por_id(query->worker_id);
        if (worker != NULL) {
            worker->ocupado = false;
            worker->query_actual_id = 0;
            worker->prioridad_query_actual = 0;
            asignar_query_a_worker_disponible(); // Asignar siguiente
        }
        
        monitor_push(&cola_exit, query);
        log_trace(logger_master, "Query %d cancelada desde EXEC", query_id);
    }
}

