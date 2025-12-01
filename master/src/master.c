#include "../include/master.h"
#include "../include/planificadores.h"
#include "../include/conexiones.h"

int main(int argc, char* argv[]) {
    
    if (argc != 2) {
        printf("Uso: %s <archivo_configuracion>\n", argv[0]);
        printf("Ejemplo: %s master.config\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    //Inicializar master con el archivo de configuración especificado
    inicializar_master(argv[1]);
  
    // Iniciar servidor de conexiones
    inicializar_conexiones_master();
    
    return 0;
}
