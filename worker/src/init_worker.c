#include "../include/init_worker.h"
#include "../include/conexiones.h"
#include "../include/query_interpreter/fetcher.h"
#include "../include/query_interpreter/query_local.h"
#include <stdio.h>

void inicializar_worker() {
    inicializar_config_worker();
    inicializar_logger_worker();
    init_fetcher(PATH_QUERIES);
    mmu_init(atoi(TAM_MEMORIA), 64, atoi(RETARDO_MEMORIA), ALGORITMO_REEMPLAZO);
    inicializar_conexiones_worker();
}

void inicializar_logger_worker() {
    // Creacion de logger
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_worker = log_create("worker.log", "WORKER_LOG", 1, log_level);
    if(logger_worker == NULL) {
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_worker() {
    // Creacion de config
    config_worker = config_create("worker.config");
    // habria que agregar config_destroy en algun lado??? aplica a todos los modulos
    if(config_worker == NULL) {
        perror("Error en la creacion del config.");
        abort();
    }

    IP_MASTER = config_get_string_value(config_worker, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config_worker, "PUERTO_MASTER");
    IP_STORAGE = config_get_string_value(config_worker, "IP_STORAGE");
    PUERTO_STORAGE = config_get_string_value(config_worker, "PUERTO_STORAGE");
    TAM_MEMORIA = config_get_string_value(config_worker, "TAM_MEMORIA");
    RETARDO_MEMORIA = config_get_string_value(config_worker, "RETARDO_MEMORIA");
    ALGORITMO_REEMPLAZO = config_get_string_value(config_worker, "ALGORITMO_REEMPLAZO");
    PATH_QUERIES = config_get_string_value(config_worker, "PATH_QUERIES");
    LOG_LEVEL = config_get_string_value(config_worker, "LOG_LEVEL");
}