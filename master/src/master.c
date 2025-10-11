#include "../include/master.h"
#include "../include/planificadores.h"
#include "../include/conexiones.h"

int main(int argc, char* argv[]) {

    //Inicializar master
    inicializar_master();
  
    // Iniciar servidor de conexiones
    inicializar_conexiones_master();
    
    return 0;
}
