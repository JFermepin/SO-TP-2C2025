#include "../include/worker.h"
#include "../include/init_worker.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    // plantear manejo de tests (aplica a todos los modulos)

    // No se ingresó identificador
    if(argc != 2) {
        fprintf(stderr, "Error: Se debe pasar el identificador del Worker.\n");
        fprintf(stderr, "Uso: %s <identificador>\n", argv[0]);
        return EXIT_FAILURE; // Código de error
    }

    WORKER_ID = atoi(argv[1]);

    // Inicializar worker
    inicializar_worker();

    return 0;
}
