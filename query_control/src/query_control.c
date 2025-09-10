#include "../include/query_control.h"

int main(int argc, char* argv[]) {

    //No se ingresó identificador
    if (argc != 3) {
        fprintf(stderr, "Error: Se debe pasar el path y la prioridad de la query.\n");
        fprintf(stderr, "Uso: %s <path> <prioridad>\n", argv[0]);
        return EXIT_FAILURE; // Código de error
    }

    PATH = argv[1];
    PRIORIDAD = atoi(argv[2]);

    //Inicializar Query Control
    inicializar_query_control();

    return 0;
}
