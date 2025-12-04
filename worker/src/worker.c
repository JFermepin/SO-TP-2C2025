#include "../include/worker.h"
#include "../include/init_worker.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {

    // Plantear manejo de tests (aplica a todos los modulos)
    if(argc != 3) {
        fprintf(stderr, "Error: Argumentos inválidos.\n");
        fprintf(stderr, "Uso: %s <config_path> <identificador>\n", argv[0]);
        return EXIT_FAILURE;
    }

    CONFIG_PATH = argv[1];
    WORKER_ID = atoi(argv[2]);

    if(WORKER_ID < 0) {
        fprintf(stderr, "Error: El identificador debe ser un número entero positivo.\n");
        return EXIT_FAILURE;
    }

    // Inicializar Worker
    if(inicializar_worker() == -1) {
        fprintf(stderr, "Error al inicializar el Worker.\n");
        return EXIT_FAILURE;
    }

    return 0;
}
