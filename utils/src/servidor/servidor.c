#include "servidor.h"

static int validar_puerto(const char *puerto) {
    if(!puerto || strlen(puerto) == 0)
        return -1;

    char *endptr;
    long val = strtol(puerto, &endptr, 10);
    if(endptr == puerto || *endptr != '\0' || val < 0 || val > 65535) {
        return -1;
    }
    return 0;
}

int iniciar_servidor(const char *puerto, t_log *logger) {

    log_info(logger, "Iniciando servidor...");

    int socket_servidor = -1;
    struct addrinfo hints, *servinfo, *p;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if(validar_puerto(puerto) != 0) {
        log_error(logger, "Puerto inválido: \"%s\".", puerto);
        return -1;
    }

    int err = getaddrinfo(NULL, puerto, &hints, &servinfo);
    if(err != 0) {
        log_error(logger, "Error en getaddrinfo en puerto %s: %s.", puerto, gai_strerror(err));
        return -1;
    }

    int intento = 0;
    for(p = servinfo; p != NULL; p = p->ai_next, ++intento) {
        char host[NI_MAXHOST] = "?", serv[NI_MAXSERV] = "?";
        addr_to_text(p->ai_addr, p->ai_addrlen, host, sizeof(host), serv, sizeof(serv));

        socket_servidor = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if(socket_servidor == -1) {
            log_error(logger, "Error obteniendo el socket. Candidato %d. Destino: %s:%s. %s", intento, host, serv, strerror(errno));
            continue;
        }

        int yes = 1;
        if(setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
            int e = errno;
            log_error(logger, "Error configurando el socket. Candidato %d. Destino: %s:%s. %s", intento, host, serv, strerror(e));
            close(socket_servidor);
            socket_servidor = -1;
            continue;
        }

        if(bind(socket_servidor, p->ai_addr, p->ai_addrlen) == -1) {
            int e = errno;
            log_error(logger, "Error en bind. Candidato %d. Destino: %s:%s. %s", intento, host, serv, strerror(e));
            close(socket_servidor);
            socket_servidor = -1;
            continue;
        }

        if(listen(socket_servidor, SOMAXCONN) == -1) {
            int e = errno;
            log_error(logger, "Error en la escucha. Candidato %d. Destino: %s:%s. %s", intento, host, serv, strerror(e));
            close(socket_servidor);
            socket_servidor = -1;
            continue;
        }

        log_info(logger, "Servidor iniciado. Candidato %d. Escuchando en %s:%s. (puerto solicitado: %s)", intento, host, serv, puerto);
        break;
    }

    if(socket_servidor == -1) {
        log_error(logger, "No se pudo enlazar/escuchar en ningún candidato (intentados %d).", intento);
        freeaddrinfo(servinfo);
        return -1;
    }

    freeaddrinfo(servinfo);
    return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log *logger) {
    for(;;) {
        int socket_cliente = accept(socket_servidor, NULL, NULL);
        if(socket_cliente >= 0) {
            log_info(logger, "Se conectó un cliente.");
            return socket_cliente;
        }
        if(errno == EINTR || errno == ECONNABORTED) {
            continue;
        }
        log_error(logger, "Error aceptando un cliente: %s.", strerror(errno));
        return -1;
    }
}

// UNUSED BY NOW
int recibir_operacion(int socket_cliente, t_log *logger) {

    int cod_op;
    if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
        return cod_op;
    else {
        log_warning(logger, "Fallo recibiendo operacion, cerrando conexión...");
        close(socket_cliente);
        return -1;
    }
}