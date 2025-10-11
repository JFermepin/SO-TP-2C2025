#include "protocolo.h"

t_paquete *crear_paquete(op_code codigo) {
    t_paquete *paquete =
        malloc(sizeof(t_paquete));

    paquete->codigo_operacion = codigo;
    paquete->buffer = malloc(sizeof(t_buffer));
    paquete->buffer->size = 0;
    paquete->buffer->offset = 0;
    paquete->buffer->stream = NULL;
    return paquete;
}

void agregar_a_paquete(t_paquete *paquete, void *valor, uint32_t size) {
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + size);
    memcpy(paquete->buffer->stream + paquete->buffer->size, valor, size);
    paquete->buffer->size += size;
}

void enviar_paquete(t_paquete *paquete, int socket) {
    int size_serializado;
    void *serializado = serializar_paquete(paquete, &size_serializado);
    send(socket, serializado, size_serializado, 0);
    free(serializado);
}

void *serializar_paquete(t_paquete *paquete, int *bytes) {
    *bytes = sizeof(int) * 2 + paquete->buffer->size;
    void *stream = malloc(*bytes);
    int offset = 0;

    memcpy(stream + offset, &paquete->codigo_operacion, sizeof(op_code));
    offset += sizeof(op_code);

    memcpy(stream + offset, &paquete->buffer->size, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(stream + offset, paquete->buffer->stream, paquete->buffer->size);
    return stream;
}

t_buffer *recibir_buffer_completo(int socket) {
    t_buffer *buffer = malloc(sizeof(t_buffer));

    recv(socket, &buffer->size, sizeof(uint32_t), MSG_WAITALL);
    buffer->stream = malloc(buffer->size);
    recv(socket, buffer->stream, buffer->size, MSG_WAITALL);

    return buffer;
}

t_paquete *recibir_paquete(int socket) {
    // Agregar manejo de errores en cada recv y en cada malloc y retornar NULL en caso de error
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    recv(socket, &paquete->codigo_operacion, sizeof(op_code), MSG_WAITALL);
    recv(socket, &paquete->buffer->size, sizeof(uint32_t), MSG_WAITALL);
    paquete->buffer->offset = 0;

    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(socket, paquete->buffer->stream, paquete->buffer->size, MSG_WAITALL);

    return paquete;
}

void destruir_paquete(t_paquete *paquete) {
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

// Serializacion dinamica para strings/ints
void cargar_string_al_buffer(t_buffer *buffer, char *string) {
    uint32_t length = strlen(string) + 1;
    agregar_a_paquete((t_paquete *)buffer, &length, sizeof(uint32_t));
    agregar_a_paquete((t_paquete *)buffer, string, length);
}

// Agregar que se actualice el offset
char *extraer_string_de_buffer(t_buffer *buffer) {
    int tamanio;
    memcpy(&tamanio, buffer->stream + buffer->offset, sizeof(int));
    buffer->offset += sizeof(int);
    char *string = malloc(tamanio + 1);
    memcpy(string, buffer->stream + buffer->offset, tamanio);
    string[tamanio] = '\0'; // Null-terminado
    buffer->offset += tamanio;
    return string;
}

// Agregar que se actualice el offset
int extraer_int_de_buffer(t_buffer *buffer) {
    int valor;
    // Leer desde el offset actual
    memcpy(&valor, buffer->stream + buffer->offset, sizeof(int));
    // Avanzar el offset
    buffer->offset += sizeof(int);
    return valor;
}
void enviar_codigo_operacion(int socket, op_code codigo) {
    t_paquete *paquete = crear_paquete(codigo);
    enviar_paquete(paquete, socket);
    destruir_paquete(paquete);
}

void enviar_buffer(int socket, void *data, int size) {
    send(socket, data, size, 0);
}
