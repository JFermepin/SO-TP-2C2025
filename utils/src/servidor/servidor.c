#include "servidor.h"

int iniciar_servidor(char* puerto, t_log* logger){

	log_info(logger, "Iniciando servidor...");

	int socket_servidor;
	struct addrinfo hints, *servinfo, *p;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
	if (socket_servidor == -1) {
		//perror("socket");
		freeaddrinfo(servinfo);
		log_error(logger, "Error obteniendo el socket. Cerrando...");
		exit(EXIT_FAILURE);
	}

	if (bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen) == -1) {
		//perror("bind");
		close(socket_servidor);
		freeaddrinfo(servinfo);
		log_error(logger, "Error en bind. Cerrando...");
		exit(EXIT_FAILURE);
	}

	if (listen(socket_servidor, SOMAXCONN) == -1) {
		//perror("listen");
		close(socket_servidor);
		freeaddrinfo(servinfo);
		log_error(logger, "Error en la escucha. Cerrando...");
		exit(EXIT_FAILURE);
	}

	freeaddrinfo(servinfo);
	log_info(logger, "Servidor escuchando en el puerto %s.", puerto);

	return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log* logger){

	int socket_cliente = accept(socket_servidor, NULL, NULL);
	if (socket_cliente == -1) {
		//perror("accept");
		log_error(logger, "Error aceptando un cliente. Cerrando...");
		exit(EXIT_FAILURE);
	}

	log_info(logger, "Se conectó un cliente.");

	return socket_cliente;
}

int recibir_operacion(int socket_cliente, t_log* logger){
	
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		log_warning(logger, "Fallo recibiendo operacion, cerrando conexión...");
		close(socket_cliente);
		return -1;
	}
}