#include "../include/conexiones.h"

void inicializar_conexiones_query_control(){
    conectarse_a_master();
}

void conectarse_a_master(){

    log_info(logger_query_control, "Conectandose a Master...");

    //Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_MASTER, PUERTO_MASTER, logger_query_control);

    //Enviar Handshake a Master (Prioridad y ID)
    handshake(fd_servidor);
    log_info(logger_query_control, "Prioridad y path enviado a Master");

    // Reservar memoria para pasar el socket al hilo
    socket_master = malloc(sizeof(int));
    *socket_master = fd_servidor;

    pthread_t master_tid;
    if (pthread_create(&master_tid, NULL, atender_conexion_master, NULL) != 0) {
        log_error(logger_query_control, "Error creando el hilo para Master.");
        free(socket_master);
        exit(EXIT_FAILURE);
    }

    pthread_join(master_tid, NULL);
    //TODO ver si aca se puede hacer detach tmb y mantener vivo al modulo desde otro lado
    log_info(logger_query_control, "Hilo para el Master creado.");

}

void* atender_conexion_master(){

    //Bucle principal para atender peticiones del Master
    while (1) {
        t_paquete* paquete = recibir_paquete(*socket_master);
        
        if (paquete == NULL) {
            log_error(logger_query_control, "Error al recibir paquete de Master o cliente desconectado");
            break;
        }
        
        switch (paquete->codigo_operacion) {
        //TODO
        default:
            log_info(logger_query_control, "Operación recibida: %d", paquete->codigo_operacion);            
            //log_warning(logger_query_control, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }
        
        destruir_paquete(paquete);
    }
    
    close(*socket_master);
    log_info(logger_query_control, "Conexión cerrada con Master");
    return NULL;
}

void handshake(int fd_servidor){
    tipo_modulo modulo = QUERY_CONTROL;
    t_paquete* handshake_data = crear_paquete(HANDSHAKE);
    agregar_a_paquete(handshake_data, &modulo, sizeof(tipo_modulo));
    agregar_a_paquete(handshake_data, &PRIORIDAD, sizeof(int));
    int longitud_path = strlen(PATH) + 1;  // Cambiar de uint32_t a int
    agregar_a_paquete(handshake_data, &longitud_path, sizeof(int));  // Cambiar a sizeof(int)
    agregar_a_paquete(handshake_data, PATH, longitud_path);  // Quitar el &
    enviar_paquete(handshake_data, fd_servidor);
    destruir_paquete(handshake_data);
}