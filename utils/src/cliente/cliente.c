#include "cliente.h"

int crear_conexion(const char *ip, const char *puerto, t_log *logger) {

    log_info(logger, "Iniciando cliente...");

    int socket_cliente = -1;
    struct addrinfo hints, *servinfo, *p;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    int err = getaddrinfo(ip, puerto, &hints, &servinfo);
    if(err != 0) {
        log_error(logger, "Error en getaddrinfo para %s:%s. %s", ip, puerto, gai_strerror(err));
        return -1;
    }

    int intento = 0;
    for(p = servinfo; p != NULL; p = p->ai_next, ++intento) {
        char host[NI_MAXHOST] = "?", serv[NI_MAXSERV] = "?";
        addr_to_text(p->ai_addr, p->ai_addrlen, host, sizeof(host), serv, sizeof(serv));

        socket_cliente = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if(socket_cliente == -1) {
            log_error(logger, "Error obteniendo el socket. Candidato %d. Destino: %s:%s. %s", intento, host, serv, strerror(errno));
            continue;
        }

        if(connect(socket_cliente, p->ai_addr, p->ai_addrlen) == -1) {
            int e = errno;
            log_error(logger, "Error conectando con el socket. Candidato %d. Destino: %s:%s. %s", intento, host, serv, strerror(e));
            close(socket_cliente);
            socket_cliente = -1;
            continue;
        }

        log_info(logger, "Cliente conectado. Candidato %d. Destino: %s:%s (solicitado: %s:%s)", intento, host, serv, ip, puerto);
        freeaddrinfo(servinfo);
        return socket_cliente;
    }

    log_error(logger, "No se pudo conectar con el servidor %s:%s. (intentados %d)", ip, puerto, intento);
    freeaddrinfo(servinfo);
    return -1;
}