#include "./protocolo/protocolo.h"
#include <cspecs/cspec.h>

static t_buffer buffer;

static void buffer_reset(t_buffer *buffer) {
    free(buffer->stream);
    buffer->size = 0;
    buffer->offset = 0;
    buffer->stream = NULL;
}

context(test_protocolo_buffer) {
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
}