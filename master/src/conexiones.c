#include "../include/conexiones.h"
#include "../include/planificadores.h"
#include "../include/atender_query.h"
#include "../include/estructuras.h"
#include "../include/monitores_sem.h"

void inicializar_conexiones_master() {

    fd_master = iniciar_servidor(PUERTO_ESCUCHA, logger_master);
    if(fd_master == -1) {
        log_error(logger_master, "No se pudo iniciar el servidor. Cerrando...");
        exit(EXIT_FAILURE); // TODO: cambiar a un return -1
    }

    log_info(logger_master, "Aguardando clientes...");

    gestionar_clientes();
}

void gestionar_clientes() {

    while(1) {
        int fd_cliente = esperar_cliente(fd_master, logger_master);

        t_paquete *handshake_data;
        handshake_data = recibir_paquete(fd_cliente); // TODO: chequear error

        if(handshake_data->opcode == HANDSHAKE) {

            // TODO: pasar deserializacion a funcion aparte??? deserializar todo junto y dejarlo en un struct??? analizar viabilidad
            int tipo_cliente;
            extraer_int_de_buffer(handshake_data->buffer, &tipo_cliente); // TODO: chequear error
            switch(tipo_cliente) {
            case QUERY_CONTROL:
                int prioridad;
                extraer_int_de_buffer(handshake_data->buffer, &prioridad);
                char *archivo_query = extraer_string_de_buffer(handshake_data->buffer);
                //CREACION DE QUERY
                t_query* nueva_query = malloc(sizeof(t_query));
                nueva_query->id = generar_query_id();
                nueva_query->fd_query_control = fd_cliente;
                nueva_query->path_archivo = string_duplicate(archivo_query);
                nueva_query->pc = 0;
                nueva_query->prioridad_original = prioridad;
                nueva_query->prioridad = prioridad;
                nueva_query->fue_desalojada = false;
                nueva_query->tiempo_llegada_ready = NULL;    
                nueva_query->tiempo_ultimo_aging = NULL;     
                nueva_query->tiempo_inicio_ejecucion = NULL; 
                nueva_query->tiempo_fin_ejecucion = NULL;    
                nueva_query->worker_id = -1;

                uint32_t nuevo_nivel_multiprocesamiento = aumentarNivelMultiprocesamiento();
                log_info(logger_master, "Se conectó un Query Control para ejecutar la Query: %s con prioridad: %d,- ID asignado: %d Nivel de multiprocesamiento %d", archivo_query, prioridad, nueva_query -> id, nuevo_nivel_multiprocesamiento);
                free(archivo_query);

                pthread_t query_control_tid;
                // create detached thread??
                if (pthread_create(&query_control_tid, NULL, atender_conexion_query_control, nueva_query) != 0) {
                    log_error(logger_master, "Error creando el hilo para Query Control");
                    free(nueva_query->path_archivo);
                    free(nueva_query);
                    close(fd_cliente);
                    exit(EXIT_FAILURE);
                }
                pthread_detach(query_control_tid);
                log_info(logger_master, "Hilo para el Query Control creado.");
                destruir_paquete(handshake_data);
                break;

            case WORKER:

                int id;
                extraer_int_de_buffer(handshake_data->buffer, &id);
                uint32_t nuevo_nivel_multiprocesamiento_worker = aumentarNivelMultiprocesamiento();
                log_info(logger_master, "## Se conecta el Worker %d - Cantidad total de Workers: %d", id, nuevo_nivel_multiprocesamiento_worker);

                t_worker* nuevo_worker = malloc(sizeof(t_worker));
                nuevo_worker -> worker_id = id;
                nuevo_worker -> fd_worker = fd_cliente;
                nuevo_worker -> ocupado = false;
                nuevo_worker -> query_actual_id = -1;
                nuevo_worker -> prioridad_query_actual = -1;
                
                pthread_mutex_lock(&mutex_workers_conectados);
                list_add(workers_conectados, nuevo_worker);
                pthread_mutex_unlock(&mutex_workers_conectados);
                
                // Señalar que hay un worker disponible
                sem_post(contador_workers_disponibles);

                pthread_t worker_tid;
                // create detached thread??
                if (pthread_create(&worker_tid, NULL, atender_conexion_worker, nuevo_worker) != 0) {
                    log_error(logger_master, "Error creando el hilo para Worker");
                    free(nuevo_worker);
                    close(fd_cliente);
                    exit(EXIT_FAILURE);
                }

                pthread_detach(worker_tid);
                log_info(logger_master, "Hilo para el Worker creado.");
                destruir_paquete(handshake_data);
                break;

            default:

                log_warning(logger_master, "Cliente desconocido, cerrando conexión...");
                close(fd_cliente);
                destruir_paquete(handshake_data);
                break;
            }

        } else {

            log_warning(logger_master, "No se recibió handshake, cerrando conexión...");
            close(fd_cliente);
            destruir_paquete(handshake_data);
        }
    }
}
