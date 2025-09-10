#include "cliente.h"

int crear_conexion(char *ip, char* puerto, t_log* logger){
	
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	int socket_cliente = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);
	if (socket_cliente == -1) {
		//perror("socket");
		log_error(logger, "Error obteniendo el socket. Cerrando...");
		freeaddrinfo(server_info);
		exit(EXIT_FAILURE);
	}

	if (connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == -1) {
		//perror("connect");
		log_error(logger, "Error conectando con el socket. Cerrando...");
		close(socket_cliente);
		freeaddrinfo(server_info);
		exit(EXIT_FAILURE);
	}

	freeaddrinfo(server_info);
	log_info(logger, "Conectado correctamente al servidor. IP:%s, Puerto: %s", ip, puerto);

	return socket_cliente;
}