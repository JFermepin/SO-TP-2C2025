#include "./cliente/cliente.h"
#include "./servidor/servidor.h"
#include <cspecs/cspec.h>

#define TEST_PORT_SERVER "8080"

#define TEST_IP "127.0.0.1"

static t_log *logger;

context(test_servidor) {

    describe("SERVIDOR - iniciar_servidor") {
        before {
            logger = log_create("test_servidor.log", "TEST_SERVIDOR", false, LOG_LEVEL_DEBUG);
        }
        end

        after {
            log_destroy(logger);
        }
        end

        it("inicia el servidor correctamente en un puerto disponible") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            struct sockaddr_storage ss;
            socklen_t len = sizeof(ss);

            should_int(getsockname(socket_servidor, (struct sockaddr *)&ss, &len)) be equal to(0);

            close(socket_servidor);
        }
        end

        it("reusa la direccion al cerrar y reiniciar el servidor") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            close(socket_servidor);

            int socket_servidor_2 = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor_2 >= 0) be truthy;

            close(socket_servidor_2);
        }
        end

        it("falla al intentar iniciar en un puerto invalido") {
            int socket_servidor = iniciar_servidor("99999", logger);
            should_int(socket_servidor) be equal to(-1);

            socket_servidor = iniciar_servidor("abc", logger);
            should_int(socket_servidor) be equal to(-1);

            socket_servidor = iniciar_servidor("-1", logger);
            should_int(socket_servidor) be equal to(-1);

            socket_servidor = iniciar_servidor("", logger);
            should_int(socket_servidor) be equal to(-1);

            socket_servidor = iniciar_servidor(NULL, logger);
            should_int(socket_servidor) be equal to(-1);
        }
        end

        it("falla al intentar iniciar en un puerto ocupado") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            int socket_servidor_2 = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor_2) be equal to(-1);

            close(socket_servidor);
        }
        end
    }
    end

    describe("SERVIDOR - esperar_cliente") {

        before {
            logger = log_create("test_servidor.log", "TEST_SERVIDOR", false, LOG_LEVEL_DEBUG);
        }
        end

        after {
            log_destroy(logger);
        }
        end

        it("acepta un cliente que se conecta") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            int fd_cliente = crear_conexion(TEST_IP, TEST_PORT_SERVER, logger);
            should_int(fd_cliente >= 0) be truthy;

            int socket_aceptado = esperar_cliente(socket_servidor, logger);
            should_int(socket_aceptado >= 0) be truthy;

            close(fd_cliente);
            close(socket_aceptado);
            close(socket_servidor);
        }
        end

        it("acepta multiples clientes que se conectan") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            const int NUM_CLIENTES = 5;
            int fds_clientes[NUM_CLIENTES];
            for(int i = 0; i < NUM_CLIENTES; ++i) {
                fds_clientes[i] = crear_conexion(TEST_IP, TEST_PORT_SERVER, logger);
                should_int(fds_clientes[i] >= 0) be truthy;
            }

            int sockets_aceptados[NUM_CLIENTES];
            for(int i = 0; i < NUM_CLIENTES; ++i) {
                sockets_aceptados[i] = esperar_cliente(socket_servidor, logger);
                should_int(sockets_aceptados[i] >= 0) be truthy;
            }

            for(int i = 0; i < NUM_CLIENTES; ++i) {
                close(sockets_aceptados[i]);
                close(fds_clientes[i]);
            }

            close(socket_servidor);
        }
        end

        it("falla si el socket del servidor es invalido") {
            int socket_aceptado = esperar_cliente(-1, logger);
            should_int(socket_aceptado) be equal to(-1);
        }
        end
    }
    end
}
