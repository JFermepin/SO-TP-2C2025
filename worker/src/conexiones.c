#include "../include/conexiones.h"

void inicializar_conexiones_worker(){

    conectarse_a_storage();
    conectarse_a_master();

}

void conectarse_a_storage(){

    log_info(logger_worker, "Conectandose a Storage...");

    //Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_STORAGE, PUERTO_STORAGE, logger_worker);

    //Enviar Handshake a Storage (ID)
    handshake(fd_servidor);
    log_info(logger_worker, "ID enviado a Storage");

    // Reservar memoria para pasar el socket al hilo
    socket_storage = malloc(sizeof(int));
    *socket_storage = fd_servidor;

    pthread_t storage_tid;
    if (pthread_create(&storage_tid, NULL, atender_conexion_storage, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Storage.");
        free(socket_storage);
        exit(EXIT_FAILURE);
    }

    pthread_detach(storage_tid);
    log_info(logger_worker, "Hilo para el Storage creado.");

}

void conectarse_a_master(){

    log_info(logger_worker, "Conectandose a Master...");

    //Conectar como cliente a Storage
    int fd_servidor = crear_conexion(IP_MASTER, PUERTO_MASTER, logger_worker);

    //Enviar Handshake a Master (ID)
    handshake(fd_servidor);
    log_info(logger_worker, "ID enviado a Master");

    // Reservar memoria para pasar el socket al hilo
    socket_master = malloc(sizeof(int));
    *socket_master = fd_servidor;

    pthread_t master_tid;
    if (pthread_create(&master_tid, NULL, atender_conexion_master, NULL) != 0) {
        log_error(logger_worker, "Error creando el hilo para Master.");
        free(socket_master);
        exit(EXIT_FAILURE);
    }

    pthread_join(master_tid, NULL);
    //TODO ver si aca se puede hacer detach tmb y mantener vivo al modulo desde otro lado
    log_info(logger_worker, "Hilo para el Master creado.");

}

void* atender_conexion_storage(){

    //Bucle principal para atender peticiones del Storage
    while (1) {
        t_paquete* paquete = recibir_paquete(*socket_storage);
        
        if (paquete == NULL) {
            log_error(logger_worker, "Error al recibir paquete de Storage o cliente desconectado");
            break;
        }
        
        switch (paquete->codigo_operacion) {
        //TODO
        default:
            log_info(logger_worker, "Operación recibida: %d", paquete->codigo_operacion);            
            //log_warning(logger_worker, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }
        
        destruir_paquete(paquete);
    }
    
    close(*socket_storage);
    log_info(logger_worker, "Conexión cerrada con Storage");
    return NULL;
}

void* atender_conexion_master(){

    //Bucle principal para atender peticiones del Master
    while (1) {
        t_paquete* paquete = recibir_paquete(*socket_master);
        
        if (paquete == NULL) {
            log_error(logger_worker, "Error al recibir paquete de Master o cliente desconectado");
            break;
        }
        
        switch (paquete->codigo_operacion) {
        //TODO
        default:
            log_info(logger_worker, "Operación recibida: %d", paquete->codigo_operacion);            
            //log_warning(logger_worker, "Operación no reconocida: %d", paquete->codigo_operacion);
            break;
        }
        
        destruir_paquete(paquete);
    }
    
    close(*socket_master);
    log_info(logger_worker, "Conexión cerrada con Master");
    return NULL;
}

void handshake(int fd_servidor){
    tipo_modulo modulo = WORKER;
    t_paquete* handshake_data = crear_paquete(HANDSHAKE);
    agregar_a_paquete(handshake_data, &modulo, sizeof(tipo_modulo));
    agregar_a_paquete(handshake_data, &WORKER_ID, sizeof(int));
    enviar_paquete(handshake_data, fd_servidor);
    //destruir_paquete(handshake_data);
}