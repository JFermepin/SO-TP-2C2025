#include "../include/init_storage.h"
#include "../include/conexiones.h"

void inicializar_storage(){
    inicializar_config_storage();
    inicializar_logger_storage();
    inicializar_conexiones_storage();
}

void inicializar_logger_storage(){
    //Creacion de logger
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_storage = log_create("storage.log", "STORAGE_LOG", 1, log_level);
    if(logger_storage == NULL){
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_storage(){
    //Creacion de config
	config_storage = config_create("storage.config");
	if(config_storage == NULL){
		perror("Error en la creacion del config.");
		abort();
	}

    PUERTO_ESCUCHA = config_get_string_value(config_storage, "PUERTO_ESCUCHA");
    FRESH_START = config_get_string_value(config_storage, "FRESH_START");
    PUNTO_MONTAJE = config_get_string_value(config_storage, "PUNTO_MONTAJE");
    RETARDO_OPERACION = config_get_string_value(config_storage, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_string_value(config_storage, "RETARDO_ACCESO_BLOQUE");
    LOG_LEVEL = config_get_string_value(config_storage, "LOG_LEVEL");    

}