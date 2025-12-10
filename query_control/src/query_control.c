#include "../include/query_control.h"

int main(int argc, char *argv[]) {

    if(argc != 4) {
        fprintf(stderr, "Error: Argumentos inválidos.\n");
        fprintf(stderr, "Uso: %s <config_path> <archivo_query> <prioridad>\n", argv[0]);
        return EXIT_FAILURE;
    }

    CONFIG_PATH = argv[1];
    ARCHIVO_QUERY = argv[2];
    PRIORIDAD = atoi(argv[3]);

    if(PRIORIDAD < 0) {
        fprintf(stderr, "Error: Prioridad inválida. Debe ser un entero no negativo.\n");
        return EXIT_FAILURE;
    }

    // Inicializar Query Control
    if(inicializar_query_control(CONFIG_PATH) == -1) {
        fprintf(stderr, "Error: Fallo en la inicializacion de Query Control.\n");
        return EXIT_FAILURE;
    }

    return 0;
}
