#include "./cliente/cliente.h"
#include "./servidor/servidor.h"
#include <cspecs/cspec.h>

#define TEST_PORT_SERVER "8080"
#define TEST_PORT_UNUSED "8090"

#define TEST_IP "127.0.0.1"

static t_log *logger;

context(test_cliente) {

    describe("CLIENTE - crear_conexion") {
        before {
            logger = log_create("test_cliente.log", "TEST_CLIENTE", false, LOG_LEVEL_DEBUG);
        }
        end

        after {
            log_destroy(logger);
        }
        end

        it("conecta a un servidor") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            int fd_cliente = crear_conexion(TEST_IP, TEST_PORT_SERVER, logger);
            should_int(fd_cliente >= 0) be truthy;

            close(fd_cliente);
            close(socket_servidor);
        }
        end

        it("falla al conectar a un puerto sin servidor") {
            int socket_servidor = iniciar_servidor(TEST_PORT_SERVER, logger);
            should_int(socket_servidor >= 0) be truthy;

            int fd_cliente = crear_conexion(TEST_IP, TEST_PORT_UNUSED, logger);
            should_int(fd_cliente) be equal to(-1);

            close(socket_servidor);
        }
        end
    }
    end
}
