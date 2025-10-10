#include "../include/master.h"
#include "../include/planificadores.h"

int main(int argc, char* argv[]) {

    //Inicializar master
    inicializar_master();

     // Crear hilo planificador 
    pthread_t planificador_tid;
    if (pthread_create(&planificador_tid, NULL, iniciar_planificador, NULL) != 0) {
        log_error(logger_master, "Error creando hilo planificador");
        return -1;
    }
    
    // Iniciar servidor de conexiones
    inicializar_conexiones_master();
    
    return 0;
}
