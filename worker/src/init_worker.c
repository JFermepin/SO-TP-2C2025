#include "../include/init_worker.h"
#include "../include/conexiones.h"
#include "../include/mmu.h"
#include "../include/query_interpreter/fetcher.h"
#include "../include/query_interpreter/query_local.h"
#include <stdio.h>

int inicializar_worker() {

    if(inicializar_config_worker() == -1) {
        return -1;
    }

    if(inicializar_logger_worker() == -1) {
        return -1;
    }

    if(conectarse_a_storage() == -1) {
        return -1;
    }

    init_fetcher(PATH_QUERIES);
    mmu_init(atoi(TAM_MEMORIA), TAM_PAGINA, atoi(RETARDO_MEMORIA), ALGORITMO_REEMPLAZO);

    if(conectarse_a_master() == -1) {
        return -1;
    }

    return 0;
}

int inicializar_logger_worker() {

    // Creacion de logger

    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    if(log_level == -1) {
        fprintf(stderr, "Error: Nivel de log inválido: %s\n", LOG_LEVEL);
        return -1;
    }

    logger_worker = log_create("worker.log", "WORKER_LOG", 1, log_level);
    if(logger_worker == NULL) {
        fprintf(stderr, "Error en la creacion del logger.\n");
        return -1;
    }

    return 0;
}

int inicializar_config_worker() {
    // Creacion de config
    config_worker = config_create(CONFIG_PATH);
    if(config_worker == NULL) {
        fprintf(stderr, "Error en la creacion del config, path: %s\n", CONFIG_PATH);
        return -1;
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

    if(IP_MASTER == NULL || PUERTO_MASTER == NULL || IP_STORAGE == NULL ||
       PUERTO_STORAGE == NULL || TAM_MEMORIA == NULL || RETARDO_MEMORIA == NULL ||
       ALGORITMO_REEMPLAZO == NULL || PATH_QUERIES == NULL || LOG_LEVEL == NULL) {
        fprintf(stderr, "Error: Faltan parámetros en el archivo de configuración.\n");
        return -1;
    }

    return 0;
}

void liberar_recursos_worker() {
    if(config_worker) {
        config_destroy(config_worker);
        config_worker = NULL;
    }

    if(logger_worker) {
        log_destroy(logger_worker);
        logger_worker = NULL;
    }
}