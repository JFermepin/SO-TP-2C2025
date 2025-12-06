#include "protocolo.h"

// ---------- IO Helpers ----------

static ssize_t send_all(int socket, const void *data, size_t size) {
    size_t total_sent = 0;
    while(total_sent < size) {
        ssize_t sent = send(socket, data + total_sent, size - total_sent, MSG_NOSIGNAL);

        if(sent <= 0) {
            if(errno == EINTR)
                continue; // reintentar en caso de interrupción por señal
            else
                return -1;
        }

        total_sent += sent;
    }
    return total_sent;
}

static ssize_t recv_all(int socket, void *buffer, size_t size) {

    size_t total_received = 0;
    while(total_received < size) {
        ssize_t received = recv(socket, buffer + total_received, size - total_received, MSG_WAITALL);

        if(received <= 0) {
            if(errno == EINTR)
                continue; // reintentar en caso de interrupción por señal
            else
                return -1;
        }

        total_received += (size_t)received;
    }
    return total_received;
}

// ---------- Buffer Helpers ----------

static int buffer_append(t_buffer *buffer, const void *data, uint32_t size) {
    if(!buffer || (!data && size > 0))
        return -1;

    if(UINT32_MAX - buffer->size < size)
        return -1; // Evitar overflow

    uint32_t new_size = buffer->size + size;
    void *new_stream = realloc(buffer->stream, new_size);
    if(!new_stream)
        return -1;

    if(size > 0)
        memcpy(new_stream + buffer->size, data, size);

    buffer->stream = new_stream;
    buffer->size = new_size;
    return 0;
}

static int buffer_read(t_buffer *buffer, void *out_data, uint32_t size) {
    if(!buffer || buffer->offset + size > buffer->size || UINT32_MAX - buffer->offset < size)
        return -1;

    if(size > 0 && out_data)
        memcpy(out_data, buffer->stream + buffer->offset, size);

    buffer->offset += size;
    return 0;
}

// ---------- API Paquetes ----------

t_paquete *crear_paquete(t_opcode opcode) {
    t_paquete *paquete = malloc(sizeof(*paquete));
    if(!paquete) {
        return NULL;
    }
    paquete->opcode = opcode;
    paquete->buffer = malloc(sizeof(*paquete->buffer));
    if(!paquete->buffer) {
        free(paquete);
        return NULL;
    }
    paquete->buffer->size = 0;
    paquete->buffer->offset = 0;
    paquete->buffer->stream = NULL;
    return paquete;
}

static int serializar_paquete_en(t_paquete *paquete, void **out_stream, uint32_t *out_size) {
    if(!paquete || !paquete->buffer || !out_stream || !out_size)
        return -1;

    const uint32_t opcode = (uint32_t)paquete->opcode;
    const uint32_t buffer_size = paquete->buffer->size;
    const uint32_t header_size = sizeof(uint32_t) * 2; // opcode + buffer_size

    if(buffer_size > 0 && !paquete->buffer->stream)
        return -1; // inconsistencia en el paquete

    if(UINT32_MAX - header_size < buffer_size)
        return -1; // evitar overflow

    const uint32_t total_size = header_size + buffer_size;
    void *stream = malloc((size_t)total_size);
    if(!stream)
        return -1;

    void *ptr = stream;
    memcpy(ptr, &opcode, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    memcpy(ptr, &buffer_size, sizeof(uint32_t));
    ptr += sizeof(uint32_t);
    if(buffer_size > 0)
        memcpy(ptr, paquete->buffer->stream, buffer_size);

    *out_stream = stream;
    *out_size = total_size;
    return 0;
}

int enviar_paquete(t_paquete *paquete, int socket) {
    void *stream = NULL;
    uint32_t stream_size = 0;

    if(serializar_paquete_en(paquete, &stream, &stream_size) != 0) {
        free(stream);
        return -1;
    }

    if(send_all(socket, stream, stream_size) == -1) {
        free(stream);
        return -1;
    }

    free(stream);
    return 0;
}

t_paquete *recibir_paquete(int socket) {
    t_paquete *paquete = malloc(sizeof(*paquete));
    if(!paquete)
        return NULL;

    paquete->buffer = malloc(sizeof(*paquete->buffer));
    if(!paquete->buffer) {
        free(paquete);
        return NULL;
    }

    paquete->buffer->offset = 0;
    paquete->buffer->stream = NULL;
    paquete->buffer->size = 0;

    if(recv_all(socket, &paquete->opcode, sizeof(uint32_t)) == -1) {
        destruir_paquete(paquete);
        return NULL;
    }

    if(recv_all(socket, &paquete->buffer->size, sizeof(uint32_t)) == -1) {
        destruir_paquete(paquete);
        return NULL;
    }

    if(paquete->buffer->size > 0) {
        paquete->buffer->stream = malloc(paquete->buffer->size);
        if(!paquete->buffer->stream) {
            destruir_paquete(paquete);
            return NULL;
        }

        if(recv_all(socket, paquete->buffer->stream, paquete->buffer->size) == -1) {
            destruir_paquete(paquete);
            return NULL;
        }
    }

    return paquete;
}

void destruir_paquete(t_paquete *paquete) {
    if(!paquete)
        return;
    if(paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    free(paquete);
}

// ---------- Serializacion dinamica ----------

int cargar_string_al_buffer(t_buffer *buffer, const char *string) {
    if(!buffer || !string)
        return -1;

    uint32_t size = (uint32_t)(strlen(string) + 1);

    if(buffer_append(buffer, &size, sizeof(uint32_t)) != 0)
        return -1;

    if(buffer_append(buffer, string, size) != 0)
        return -1;

    return 0;
}

char *extraer_string_de_buffer(t_buffer *buffer) {
    if(!buffer)
        return NULL;

    uint32_t size = 0;

    if(buffer_read(buffer, &size, sizeof(uint32_t)) != 0)
        return NULL;

    if(size == 0)
        return NULL; // string de largo 0 no tiene sentido porque deberia tener al menos el null terminator

    char *string = malloc(size);
    if(!string)
        return NULL;

    if(buffer_read(buffer, string, size) != 0) {
        free(string);
        return NULL;
    }

    string[size - 1] = '\0'; // asegurar null terminator
    return string;
}

void *extraer_bytes_del_buffer(t_buffer *buffer) {
    if(!buffer)
        return NULL;

    uint32_t size = 0;

    // Leer tamaño
    if(buffer_read(buffer, &size, sizeof(uint32_t)) != 0)
        return NULL;

    if(size == 0)
        return NULL; // bloque vacío (raro pero válido)

    void *data = malloc(size);
    if(!data)
        return NULL;

    // Leer bytes en bruto
    if(buffer_read(buffer, data, size) != 0) {
        free(data);
        return NULL;
    }

    return data;
}

int cargar_bytes_al_buffer(t_buffer *buffer, const void *src, uint32_t size) {
    if(!buffer || !src)
        return -1;

    // Guardar tamaño
    if(buffer_append(buffer, &size, sizeof(uint32_t)) != 0)
        return -1;

    // Guardar bytes crudos
    if(buffer_append(buffer, src, size) != 0)
        return -1;

    return 0;
}

int cargar_int_al_buffer(t_buffer *buffer, int value) {
    return buffer_append(buffer, &value, (uint32_t)sizeof value);
}

int extraer_int_de_buffer(t_buffer *buffer, int *out_value) {
    if(!buffer || !out_value)
        return -1;

    if(buffer_read(buffer, out_value, sizeof *out_value) != 0)
        return -1;

    return 0;
}
void enviar_codigo_operacion(int socket, t_opcode codigo) {
    t_paquete *paquete = crear_paquete(codigo);
    enviar_paquete(paquete, socket);
    destruir_paquete(paquete);
}

void enviar_buffer(int socket, void *data, int size) {
    send(socket, data, size, 0);
}
