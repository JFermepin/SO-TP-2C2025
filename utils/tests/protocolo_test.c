#include "./protocolo/protocolo.h"
#include <cspecs/cspec.h>

static t_buffer buffer;
static int fds[2];

static void buffer_reset(t_buffer *buffer) {
    free(buffer->stream);
    buffer->size = 0;
    buffer->offset = 0;
    buffer->stream = NULL;
}

context(test_protocolo_buffer) {
    describe("crear_paquete") {
        it("inicializa con opcode y buffer vacio") {
            t_paquete *p = crear_paquete(HANDSHAKE);

            should_ptr(p) not be null;
            should_int(p->opcode) be equal to(HANDSHAKE);
            should_ptr(p->buffer) not be null;
            should_int(p->buffer->size) be equal to(0);
            should_int(p->buffer->offset) be equal to(0);
            should_ptr(p->buffer->stream) be null;

            destruir_paquete(p);
        }
        end
    }
    end

    describe("enviar_paquete + recribir_paquete") {
        before {
            socketpair(AF_UNIX, SOCK_STREAM, 0, fds);
        }
        end

        after {
            close(fds[0]);
            close(fds[1]);
        }

        end

        it("envia y recibe un paquete con payload") {
            t_paquete *enviado = crear_paquete(HANDSHAKE);
            cargar_string_al_buffer(enviado->buffer, "test");

            should_int(enviar_paquete(enviado, fds[0])) be equal to(0);

            t_paquete *recibido = recibir_paquete(fds[1]);
            should_ptr(recibido) not be null;
            should_int(recibido->opcode) be equal to(HANDSHAKE);

            char *mensaje = extraer_string_de_buffer(recibido->buffer);
            should_ptr(mensaje) not be null;
            should_bool(strcmp(mensaje, "test") == 0) be truthy;

            free(mensaje);
            destruir_paquete(recibido);
            destruir_paquete(enviado);
        }
        end

        it("maneja paquetes sin payload") {
            t_paquete *enviado = crear_paquete(HANDSHAKE);

            should_int(enviar_paquete(enviado, fds[0])) be equal to(0);

            t_paquete *recibido = recibir_paquete(fds[1]);
            should_ptr(recibido) not be null;
            should_int(recibido->opcode) be equal to(HANDSHAKE);
            should_int(recibido->buffer->size) be equal to(0);
            should_ptr(recibido->buffer->stream) be null;

            destruir_paquete(recibido);
            destruir_paquete(enviado);
        }
        end

        it("retorna error si el peer se desconecta durante el envío") {
            t_paquete *enviado = crear_paquete(HANDSHAKE);
            cargar_string_al_buffer(enviado->buffer, "test");

            close(fds[1]); // desconectar el peer

            should_int(enviar_paquete(enviado, fds[0])) be equal to(-1);

            destruir_paquete(enviado);
        }
        end

        it("retorna NULL si el peer se desconecta durante la recepción") {
            t_paquete *enviado = crear_paquete(HANDSHAKE);
            cargar_string_al_buffer(enviado->buffer, "test");

            should_int(enviar_paquete(enviado, fds[0])) be equal to(0);

            close(fds[0]); // desconectar el peer

            t_paquete *recibido = recibir_paquete(fds[1]);
            should_ptr(recibido) be null;

            destruir_paquete(enviado);
        }
        end

        it("soporta enviar y recibir múltiples paquetes en secuencia") {
            const int N = 5;
            t_paquete *paquetes[N];

            for(int i = 0; i < N; i++) {
                paquetes[i] = crear_paquete(HANDSHAKE);
                char msg[16];
                snprintf(msg, sizeof(msg), "msg %d", i + 1);
                cargar_string_al_buffer(paquetes[i]->buffer, msg);

                should_int(enviar_paquete(paquetes[i], fds[0])) be equal to(0);
            }

            for(int i = 0; i < N; i++) {
                t_paquete *recibido = recibir_paquete(fds[1]);
                should_ptr(recibido) not be null;
                should_int(recibido->opcode) be equal to(HANDSHAKE);

                char *mensaje = extraer_string_de_buffer(recibido->buffer);
                char expected[16];
                snprintf(expected, sizeof(expected), "msg %d", i + 1);
                should_bool(strcmp(mensaje, expected) == 0) be truthy;

                free(mensaje);
                destruir_paquete(recibido);
            }

            for(int i = 0; i < N; i++) {
                destruir_paquete(paquetes[i]);
            }
        }
        end
    }
    end

    describe("destruir_paquete") {
        it("maneja NULL sin fallar") {
            destruir_paquete(NULL);
        }
        end

        it("libera correctamente un paquete con buffer NULL") {
            t_paquete *p = crear_paquete(HANDSHAKE);
            destruir_paquete(p);
        }
        end

        it("libera correctamente un paquete con buffer con stream") {
            t_paquete *p = crear_paquete(HANDSHAKE);

            cargar_string_al_buffer(p->buffer, "test");

            destruir_paquete(p);
        }
        end
    }
    end

    describe("cargar_string_al_buffer") {
        before {
            buffer_reset(&buffer);
        }
        end

        it("falla si el buffer es NULL") {
            should_int(cargar_string_al_buffer(NULL, "hola")) be equal to(-1);
            should_int(buffer.size) be equal to(0);
            should_ptr(buffer.stream) be null;
        }
        end

        it("falla si la cadena es NULL") {
            should_int(cargar_string_al_buffer(&buffer, NULL)) be equal to(-1);
            should_int(buffer.size) be equal to(0);
            should_ptr(buffer.stream) be null;
        }
        end

        it("carga una cadena no vacía") {
            const char *test_str = "hola mundo";
            uint32_t expected_size = (uint32_t)(strlen(test_str) + 1); // incluye el null terminator

            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(0);
            should_ptr(buffer.stream) not be null;

            uint32_t stored_len;
            memcpy(&stored_len, buffer.stream, sizeof(uint32_t));
            should_int(stored_len) be equal to(expected_size);

            should_int(buffer.size) be equal to(sizeof(uint32_t) + expected_size);

            const char *stored_str = (char *)buffer.stream + sizeof(uint32_t);
            should_bool(strcmp(stored_str, test_str) == 0) be truthy;
        }
        end

        it("carga una cadena vacía") {
            const char *test_str = "";
            uint32_t expected_size = 1; // solo el null terminator

            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(0);

            uint32_t stored_len;
            memcpy(&stored_len, buffer.stream, sizeof(uint32_t));
            should_int(stored_len) be equal to(expected_size);

            const char *stored_str = (char *)buffer.stream + sizeof(uint32_t);
            should_bool(strcmp(stored_str, test_str) == 0) be truthy;
        }
        end

        it("carga multiples cadenas en orden") {
            const char *a = "uno";
            const char *b = "dos";
            const char *c = "tres";

            should_int(cargar_string_al_buffer(&buffer, a)) be equal to(0);
            should_int(cargar_string_al_buffer(&buffer, b)) be equal to(0);
            should_int(cargar_string_al_buffer(&buffer, c)) be equal to(0);

            uint32_t offset = 0;

            const char *vals[] = {a, b, c};
            for(size_t i = 0; i < 3; i++) {
                uint32_t stored_len;
                memcpy(&stored_len, (char *)buffer.stream + offset, sizeof(uint32_t));
                offset += sizeof(uint32_t);
                should_int(stored_len) be equal to((uint32_t)(strlen(vals[i]) + 1));

                should_bool(strcmp((char *)buffer.stream + offset, vals[i]) == 0) be truthy;
                offset += stored_len;
            }

            should_int(buffer.size) be equal to(offset);
        }
        end

        it("protege contra overflow de tamaño y no modifica el buffer") {
            buffer.size = UINT32_MAX - 2; // dejar espacio para 2 bytes más
            buffer.stream = malloc(buffer.size);

            const char *test_str = "overflow";
            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(-1);

            should_ptr(buffer.stream) not be null;
            should_int(buffer.size) be equal to(UINT32_MAX - 2);
        }
        end

        it("acepta cadenas con caracteres especiales y espacios") {
            const char *test_str = "línea 1_@#\n¡¿línea 2?!\tcarácter especial: ñ";
            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(0);

            uint32_t stored_len;
            memcpy(&stored_len, buffer.stream, sizeof(uint32_t));
            should_int(stored_len) be equal to((uint32_t)(strlen(test_str) + 1));

            const char *stored_str = (char *)buffer.stream + sizeof(uint32_t);
            should_bool(strcmp(stored_str, test_str) == 0) be truthy;
        }
        end
    }
    end

    describe("extraer_string_de_buffer") {
        before {
            buffer_reset(&buffer);
        }
        end

        it("falla si el buffer es NULL") {
            should_ptr(extraer_string_de_buffer(NULL)) be null;
        }
        end

        it("falla si el buffer está vacío y no mueve el offset") {
            should_ptr(extraer_string_de_buffer(&buffer)) be null;
            should_int(buffer.offset) be equal to(0);
        }
        end

        it("extrae una cadena del buffer y avanza el offset") {
            const char *test_str = "hola mundo";
            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(0);

            char *extracted = extraer_string_de_buffer(&buffer);
            should_ptr(extracted) not be null;
            should_bool(strcmp(extracted, test_str) == 0) be truthy;

            should_int(buffer.offset) be equal to(sizeof(uint32_t) + (uint32_t)(strlen(test_str) + 1));

            free(extracted);
        }
        end

        it("extrae una cadena vacía del buffer y avanza el offset") {
            const char *test_str = "";
            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(0);

            char *extracted = extraer_string_de_buffer(&buffer);
            should_ptr(extracted) not be null;
            should_bool(strcmp(extracted, test_str) == 0) be truthy;

            should_int(buffer.offset) be equal to(sizeof(uint32_t) + 1);

            free(extracted);
        }
        end

        it("extrae multiples cadenas en orden y avanza el offset") {
            const char *a = "uno";
            const char *b = "dos";
            const char *c = "tres";

            should_int(cargar_string_al_buffer(&buffer, a)) be equal to(0);
            should_int(cargar_string_al_buffer(&buffer, b)) be equal to(0);
            should_int(cargar_string_al_buffer(&buffer, c)) be equal to(0);

            const char *vals[] = {a, b, c};
            uint32_t expected_offset = 0;

            for(size_t i = 0; i < 3; i++) {
                char *extracted = extraer_string_de_buffer(&buffer);
                should_ptr(extracted) not be null;
                should_bool(strcmp(extracted, vals[i]) == 0) be truthy;

                expected_offset += sizeof(uint32_t) + (uint32_t)(strlen(vals[i]) + 1);
                should_int(buffer.offset) be equal to(expected_offset);

                free(extracted);
            }

            char *extra = extraer_string_de_buffer(&buffer);
            should_ptr(extra) be null;
            should_int(buffer.offset) be equal to(expected_offset);
        }
        end

        it("mantiene el stream original inmutable: el string retornado es una copia") {
            const char *test_str = "inmutable";
            should_int(cargar_string_al_buffer(&buffer, test_str)) be equal to(0);

            void *snapshot = malloc(buffer.size);
            memcpy(snapshot, buffer.stream, buffer.size);

            char *extracted = extraer_string_de_buffer(&buffer);
            should_ptr(extracted) not be null;

            extracted[0] = 'X'; // modificar la copia

            should_bool(memcmp(snapshot, buffer.stream, buffer.size) == 0) be truthy;

            free(snapshot);
            free(extracted);
        }
        end
    }
    end

    describe("cargar_int_al_buffer") {
        before {
            buffer_reset(&buffer);
        }
        end

        it("falla si el buffer es NULL") {
            should_int(cargar_int_al_buffer(NULL, 42)) be equal to(-1);
        }
        end

        it("carga un int en un buffer vacío") {
            int value = 42;
            should_int(cargar_int_al_buffer(&buffer, value)) be equal to(0);

            should_int(buffer.size) be equal to(sizeof(int));
            should_ptr(buffer.stream) not be null;

            should_bool(memcmp(buffer.stream, &value, sizeof(int)) == 0) be truthy;
        }
        end

        it("carga multiples ints al buffer en orden") {
            int values[] = {1, 2, 3, 4, 5};
            size_t count = sizeof(values) / sizeof(values[0]);

            for(size_t i = 0; i < count; i++) {
                should_int(cargar_int_al_buffer(&buffer, values[i])) be equal to(0);
                should_int(buffer.size) be equal to(sizeof(int) * (i + 1));
            }

            should_int(buffer.size) be equal to(sizeof(int) * count);
            should_ptr(buffer.stream) not be null;

            for(size_t i = 0; i < count; i++) {
                should_bool(memcmp((char *)buffer.stream + i * sizeof(int), &values[i], sizeof(int)) == 0) be truthy;
            }
        }
        end

        it("protege contra overflow de tamaño y no modifica el buffer") {
            buffer.size = UINT32_MAX - 2; // dejar espacio para 2 bytes más
            buffer.offset = 0;
            buffer.stream = malloc(buffer.size);
            should_ptr(buffer.stream) not be null;

            int value = 42;
            should_int(cargar_int_al_buffer(&buffer, value)) be equal to(-1);

            should_int(buffer.size) be equal to(UINT32_MAX - 2);
            should_ptr(buffer.stream) not be null;
        }
        end

        it("acepta valores positivos, negativos, cero y extremos") {
            int values[] = {0, -1, 1, INT32_MAX, INT32_MIN};
            size_t count = sizeof(values) / sizeof(values[0]);

            for(size_t i = 0; i < count; i++) {
                should_int(cargar_int_al_buffer(&buffer, values[i])) be equal to(0);
                should_int(buffer.size) be equal to(sizeof(int) * (i + 1));
            }

            should_int(buffer.size) be equal to(sizeof(int) * count);
            should_ptr(buffer.stream) not be null;

            for(size_t i = 0; i < count; i++) {
                should_bool(memcmp((char *)buffer.stream + i * sizeof(int), &values[i], sizeof(int)) == 0) be truthy;
            }
        }
        end
    }
    end

    describe("extraer_int_de_buffer") {
        before {
            buffer_reset(&buffer);
        }
        end

        it("falla si el buffer es NULL") {
            int out_value;
            should_int(extraer_int_de_buffer(NULL, &out_value)) be equal to(-1);
            should_int(buffer.offset) be equal to(0);
        }
        end

        it("falla si out_value es NULL") {
            should_int(extraer_int_de_buffer(&buffer, NULL)) be equal to(-1);
            should_int(buffer.offset) be equal to(0);
        }
        end

        it("falla si el buffer está vacío y no mueve el offset") {
            int out_value;
            should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(-1);
            should_int(buffer.offset) be equal to(0);
        }
        end

        it("falla si no hay bytes suficientes y no mueve el offset") {

            buffer.size = sizeof(int) - 1; // menos de lo necesario
            buffer.stream = malloc(buffer.size);
            memset(buffer.stream, 0, buffer.size);

            int out_value;
            should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(-1);
            should_int(buffer.offset) be equal to(0);
        }
        end

        it("extrae un int del buffer y avanza el offset") {
            int value = 42;
            should_int(cargar_int_al_buffer(&buffer, value)) be equal to(0);

            int out_value = 0;
            should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(0);
            should_int(out_value) be equal to(value);
            should_int(buffer.offset) be equal to(sizeof(int));
            should_int(buffer.size) be equal to(sizeof(int));
            should_ptr(buffer.stream) not be null;
        }
        end

        it("extrae multiples ints en orden y avanza el offset") {
            int values[] = {1, 2, 3, 4, 5};
            size_t count = sizeof(values) / sizeof(values[0]);

            for(size_t i = 0; i < count; i++) {
                should_int(cargar_int_al_buffer(&buffer, values[i])) be equal to(0);
            }

            for(size_t i = 0; i < count; i++) {
                int out_value = 0;
                should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(0);
                should_int(out_value) be equal to(values[i]);
                should_int(buffer.offset) be equal to(sizeof(int) * (i + 1));
            }

            int dummy = 0;
            should_int(extraer_int_de_buffer(&buffer, &dummy)) be equal to(-1);
            should_int(buffer.offset) be equal to(sizeof(int) * count);
            should_int(buffer.size) be equal to(buffer.size);
            should_ptr(buffer.stream) not be null;
        }
        end

        it("respeta un offset inicial no nulo") {
            int values[] = {10, 20, 30};
            size_t count = sizeof(values) / sizeof(values[0]);

            for(size_t i = 0; i < count; i++) {
                should_int(cargar_int_al_buffer(&buffer, values[i])) be equal to(0);
            }

            buffer.offset = sizeof(int); // saltar el primer int

            for(size_t i = 1; i < count; i++) {
                int out_value = 0;
                should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(0);
                should_int(out_value) be equal to(values[i]);
                should_int(buffer.offset) be equal to(sizeof(int) * (i + 1));
            }

            int dummy = 0;
            should_int(extraer_int_de_buffer(&buffer, &dummy)) be equal to(-1);
            should_int(buffer.offset) be equal to(sizeof(int) * count);
            should_int(buffer.size) be equal to(buffer.size);
            should_ptr(buffer.stream) not be null;
        }
        end

        it("acepta valores positivos, negativos, cero y extremos") {
            int values[] = {0, -1, 1, INT32_MAX, INT32_MIN};
            size_t count = sizeof(values) / sizeof(values[0]);

            for(size_t i = 0; i < count; i++) {
                should_int(cargar_int_al_buffer(&buffer, values[i])) be equal to(0);
            }

            for(size_t i = 0; i < count; i++) {
                int out_value = 0;
                should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(0);
                should_int(out_value) be equal to(values[i]);
                should_int(buffer.offset) be equal to(sizeof(int) * (i + 1));
            }

            int dummy = 0;
            should_int(extraer_int_de_buffer(&buffer, &dummy)) be equal to(-1);
            should_int(buffer.offset) be equal to(sizeof(int) * count);
            should_int(buffer.size) be equal to(buffer.size);
            should_ptr(buffer.stream) not be null;
        }
        end

        it("no modifica el contenido al leer") {
            int values[] = {100, 200, 300};
            size_t count = sizeof(values) / sizeof(values[0]);

            for(size_t i = 0; i < count; i++) {
                should_int(cargar_int_al_buffer(&buffer, values[i])) be equal to(0);
            }

            void *snapshot = malloc(buffer.size);
            memcpy(snapshot, buffer.stream, buffer.size);

            int out_value = 0;
            for(size_t i = 0; i < count; i++) {
                should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(0);
                should_int(out_value) be equal to(values[i]);
            }

            for(size_t i = 0; i < count; i++) {
                int expected = values[i];
                int actual;
                memcpy(&actual, (char *)snapshot + i * sizeof(int), sizeof(int));
                should_int(actual) be equal to(expected);
            }

            free(snapshot);
        }
        end

        it("protege contra overflow de offset y deja el buffer inalterado") {
            buffer.size = UINT32_MAX - 2;   // dejar espacio para 2 bytes más
            buffer.offset = UINT32_MAX - 1; // casi al final
            buffer.stream = malloc(buffer.size);

            int out_value;
            should_int(extraer_int_de_buffer(&buffer, &out_value)) be equal to(-1);
            should_int(buffer.offset) be equal to(UINT32_MAX - 1);
            should_int(buffer.size) be equal to(UINT32_MAX - 2);
            should_ptr(buffer.stream) not be null;

            free(buffer.stream);
        }
        end
    }
    end
}