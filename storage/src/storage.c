#include "../include/storage.h"
#include "../include/conexiones.h"
#include "../include/init_storage.h"

int main(int argc, char *argv[]) {

    if(argc != 2) {
        printf("Uso: %s <archivo_configuracion>\n", argv[0]);
        printf("Ejemplo: %s storage.config\n", argv[0]);
        return EXIT_FAILURE;
    }

    // Inicializar storage
    inicializar_storage(argv[1]);

    // Inicia el servidor y espera los workers
    inicializar_conexiones_storage();

    return 0;
}
