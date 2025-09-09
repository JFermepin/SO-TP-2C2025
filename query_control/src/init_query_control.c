#include "../include/init_query_control.h"
#include "../include/conexiones.h"

void inicializar_query_control(){
    inicializar_config_query_control();
    inicializar_logger_query_control();
    inicializar_conexiones_query_control();
}

void inicializar_logger_query_control(){
    //Creacion de logger
    t_log_level log_level = log_level_from_string(LOG_LEVEL);
    logger_query_control = log_create("query_control.log", "QUERY_CONTROL_LOG", 1, log_level);
    if(logger_query_control == NULL){
        perror("Error en la creacion del logger.");
        abort();
    }
}

void inicializar_config_query_control(){
    //Creacion de config
	config_query_control = config_create("query_control.config");
	if(config_query_control == NULL){
		perror("Error en la creacion del config.");
		abort();
	}

    IP_MASTER = config_get_string_value(config_query_control, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config_query_control, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value(config_query_control, "LOG_LEVEL");    

}