#include "../include/worker.h"

char *CONFIG_PATH;
int WORKER_ID;
int TAM_PAGINA;

t_log *logger_worker;
t_config *config_worker;

char *IP_MASTER;
char *PUERTO_MASTER;
char *IP_STORAGE;
char *PUERTO_STORAGE;
char *TAM_MEMORIA;
char *RETARDO_MEMORIA;
char *ALGORITMO_REEMPLAZO;
char *PATH_QUERIES;
char *LOG_LEVEL;

int *socket_storage;
int *socket_master;

t_query_local *query_actual = NULL;
pthread_mutex_t mutex_query_actual;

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
    pthread_mutex_init(&mutex_query_actual, NULL);
    // Inicializar Worker
    if(inicializar_worker() == -1) {
        fprintf(stderr, "Error al inicializar el Worker.\n");
        return EXIT_FAILURE;
    }

    return 0;
}
