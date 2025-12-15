#include "../include/init_master.h"
#include "../include/conexiones.h"
#include "../include/monitores_sem.h"
#include "../include/planificadores.h"

void inicializar_master(char* archivo_config){
    inicializar_config_master(archivo_config);
    inicializar_logger_master();
    inicializar_semaforos();
    inicializar_monitores();
    inicializar_hilo_planificador();
}

void inicializar_logger_master(){
    //Creacion de logger
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_master = log_create("master.log", "MASTER_LOG", 1, log_level);
    if(logger_master == NULL){
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_master(char* archivo_config){
    char* path = string_from_format("configs/%s", archivo_config);
	config_master = config_create(path);
	if(config_master == NULL){
		printf("Error: No se pudo cargar el archivo de configuración '%s'\n", path);
        printf("Verifique que el archivo existe y es legible.\n");
		abort();
	}

    // ESTA BIEN QUE EXTRAIGAMOS TODO COMO STRINGS????
    PUERTO_ESCUCHA = config_get_string_value(config_master, "PUERTO_ESCUCHA");
    ALGORITMO_PLANIFICACION = config_get_string_value(config_master, "ALGORITMO_PLANIFICACION");
    TIEMPO_AGING = config_get_string_value(config_master, "TIEMPO_AGING");
    LOG_LEVEL = config_get_string_value(config_master, "LOG_LEVEL");    

    free(path);
}

void inicializar_hilo_planificador() {
    pthread_t tid_planificador;
    pthread_t tid_aging;

    if (strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0) {
        if (pthread_create(&tid_planificador, NULL, hilo_planificadorFIFO, NULL) != 0) {
            log_error(logger_master, "Error creando el hilo planificador");
            exit(EXIT_FAILURE);
        }
        
    } else if (strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0) {
        if (pthread_create(&tid_planificador, NULL, hilo_planificadorPRIORIDADES, NULL) != 0) {
            log_error(logger_master, "Error creando el hilo planificador");
            exit(EXIT_FAILURE);
        }
        
        // Crear hilo de aging solo para PRIORIDADES y si está habilitado
        int tiempo_aging_ms = atoi(TIEMPO_AGING);
        if (tiempo_aging_ms > 0) {
            if (pthread_create(&tid_aging, NULL, hilo_aging, NULL) != 0) {
                log_error(logger_master, "Error creando el hilo de aging");
                exit(EXIT_FAILURE);
            }
            pthread_detach(tid_aging);
            log_trace(logger_master, "Hilo de aging creado e iniciado con intervalo %d ms", tiempo_aging_ms);
        } else {
            log_trace(logger_master, "Aging deshabilitado - TIEMPO_AGING configurado en %d ms", tiempo_aging_ms);
        }
        
    } else {
        log_error(logger_master, "Algoritmo de planificación no reconocido: %s", ALGORITMO_PLANIFICACION);
        exit(EXIT_FAILURE);
    }
    
    pthread_detach(tid_planificador);
    log_trace(logger_master, "Hilo planificador creado e iniciado");
}