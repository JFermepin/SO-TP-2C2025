#include "../include/worker.h"
#include "../include/init_worker.h"
#include <stdio.h>
#include <stdlib.h>

char *CONFIG_PATH = NULL;
int WORKER_ID = -1;

t_log *logger_worker = NULL;
t_config *config_worker = NULL;

char *IP_MASTER = NULL;
char *PUERTO_MASTER = NULL;
char *IP_STORAGE = NULL;
char *PUERTO_STORAGE = NULL;
char *TAM_MEMORIA = NULL;
char *RETARDO_MEMORIA = NULL;
char *ALGORITMO_REEMPLAZO = NULL;
char *PATH_QUERIES = NULL;
char *LOG_LEVEL = NULL;

int socket_storage = -1;
int socket_master = -1;

pthread_t tid_storage = 0;
pthread_t tid_master = 0;

// static volatile sig_atomic_t running = 1;

// static void handle_signal(int sig) {
//     running = 0;
// }

// static int install_signal_handlers() {
//     struct sigaction sa;
//     sa.sa_handler = handle_signal;
//     sigemptyset(&sa.sa_mask);
//     sa.sa_flags = 0;

//     if(sigaction(SIGINT, &sa, NULL) == -1) {
//         return -1;
//     }

//     if(sigaction(SIGTERM, &sa, NULL) == -1) {
//         return -1;
//     }

//     return 0;
// }

// static void graceful_shutdown() {
//     if(socket_master > -1) {
//         shutdown(socket_master, SHUT_RDWR);
//     }

//     if(socket_storage > -1) {
//         shutdown(socket_storage, SHUT_RDWR);
//     }

//     if(tid_master) {
//         pthread_join(tid_master, NULL);
//         tid_master = 0;
//     }

//     if(tid_storage) {
//         pthread_join(tid_storage, NULL);
//         tid_storage = 0;
//     }

//     if(socket_master > -1) {
//         close(socket_master);
//     }

//     if(socket_storage > -1) {
//         close(socket_storage);
//     }
// }

int main(int argc, char *argv[]) {
    // plantear manejo de tests (aplica a todos los modulos)

    if(argc != 3) {
        fprintf(stderr, "Error: Argumentos inválidos.\n");
        fprintf(stderr, "Uso: %s <config_path> <identificador>\n", argv[0]);
        return EXIT_FAILURE;
    }

    // atexit(liberar_recursos_worker);

    CONFIG_PATH = argv[1];
    WORKER_ID = atoi(argv[2]);

    if(WORKER_ID < 0) {
        fprintf(stderr, "Error: El identificador debe ser un número entero positivo.\n");
        return EXIT_FAILURE;
    }

    // if(install_signal_handlers() == -1) {
    //     fprintf(stderr, "Error al instalar manejadores de señal.\n");
    //     return EXIT_FAILURE;
    // }

    // Inicializar Worker
    if(inicializar_worker() == -1) {
        fprintf(stderr, "Error al inicializar el Worker.\n");
        return EXIT_FAILURE;
    }

    // // Mantener el proceso vivo para atender conexiones
    // while(running) {
    //     sleep(1);
    // }

    // graceful_shutdown();

    return 0;
}
