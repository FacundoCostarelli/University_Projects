/**
 * @file    sock-lib.c
 * @brief   [ESP] Librería auxiliar de sockets. 2do Recup 2023.
 *          [ENG] Socket helper library. 2nd Makeup exam 2023.
 *
 * @author  Facundo Costarelli
 * @date    2023
 * @course  Informática 1 — UTNBA
 */

#include "sock-lib.h"

/**
 * @brief [ESP] Conecta un cliente al servidor usando configuración de Sockets UNIX de TCP.
 *        [ENG] Connects client to server with UNIX TCP sockets config.
 */
int conectar (int port, char dest[])
{
	int	sockfd;
	struct hostent *he;	/* [ESP] Se utiliza para convertir el nombre del host a su dirección IP / [ENG] Used to convert the host name into its IP address */
	struct sockaddr_in their_addr;  /* [ESP] dirección del server donde se conectará / [ENG] address of the server to connect to */

	/* [ESP] Convertimos el nombre del host a su dirección IP
	   [ENG] Convert the host name into its IP address
	 */
	if ((he = gethostbyname ((const char *) dest)) == NULL)
	{
		herror("Error en Nombre de Host");
		exit(1);
	}
 
    /* [ESP] Creamos el socket / [ENG] Create the socket */
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1)
	{
		perror("Error en creación de socket");
		exit(1);
	}

    /* [ESP] Establecemos their_addr con la direccion del server
       [ENG] Set their_addr to the server address
     */
	their_addr.sin_family = AF_INET;
	their_addr.sin_port = htons(port);
	their_addr.sin_addr = *((struct in_addr *)he->h_addr);
	bzero(&(their_addr.sin_zero), 8);

    /* [ESP] Intentamos conectarnos con el servidor / [ENG] Try to connect to the server */
	if (connect(sockfd, (struct sockaddr *)&their_addr, sizeof(struct sockaddr)) == -1)
	{
		perror("Error tratando de conectar al server");
		exit(1);
	}
	return sockfd;
}

/**
 * @brief [ESP] Declara socket para el servidor.
 *        [ENG] Open a server socket.
 */
int Open_conection ( struct sockaddr_in * my_addr, int port)
{
	int	sockaux;	/* [ESP] socket auxiliar / [ENG] auxiliary socket*/
	int	aux; 		/* [ESP] variable auxiliar / [ENG] auxiliary variable*/

	/* [ESP] Crea un socket y verifica si hubo algún error / [ENG] Create a socket and check for errors*/
	if ((sockaux = socket(AF_INET, SOCK_STREAM, 0)) == -1) 
	{
		fprintf(stderr, "Error en función socket. Código de error %s\n", strerror(sockaux));
		return -1;
	}

    /* [ESP] Asignamos valores a la estructura my_addr / [ENG] Assign values to the my_addr structure */
	my_addr->sin_family = AF_INET;		/* [ESP] familia de sockets INET para UNIX / [ENG] INET socket family for UNIX*/
	my_addr->sin_port = htons(port);	/* [ESP] convierte el entero formato PC a
						entero formato network
						[ENG] convert the integer from host format to
						network format
 */
	my_addr->sin_addr.s_addr = INADDR_ANY;	/* [ESP] automaticamente usa la IP local / [ENG] automatically use the local IP */
	bzero(&(my_addr->sin_zero), 8);		/* [ESP] rellena con ceros el resto de la
						 estructura
						 [ENG] fill the rest of the structure
						 with zeros
 */

	/* [ESP] Con la estructura sockaddr_in completa, se declara en el Sistema que este proceso escuchará pedidos por la IP y el port definidos
	   [ENG] With sockaddr_in complete, tell the system that this process will listen on the given IP and port
	 */
	if ( (aux = bind (sockaux, (struct sockaddr *) my_addr, sizeof(struct sockaddr))) == -1)
	{
		fprintf(stderr, "Error en función bind. Código de error %s\n", strerror(aux));
		return -1;
	}
	/* [ESP] Habilitamos el socket para recibir conexiones, con una cola de conexiones en espera que tendrá como máximo el tamaño especificado en BACKLOG
	   [ENG] Enable the socket to accept connections, with a waiting queue of at most BACKLOG connections
	 */
	if ((aux = listen (sockaux, BACKLOG)) == -1)
	{
		fprintf(stderr, "Error en función listen. Código de error %s\n", strerror(aux));
		return -1;
        }
	return sockaux;
}

/**
 * @brief [ESP] Función para aceptar pedidos entrantes de clientes en la cola.
 *        [ENG] Function for accepting incoming requests from clients in the queue.
 */
int Aceptar_pedidos (int sockfd)
{
	int newfd; 	/* [ESP] Por este socket duplicado del inicial se transaccionará / [ENG] Data is exchanged through this socket, duplicated from the first one*/
    struct sockaddr_in their_addr;  /* [ESP] Contendra la direccion IP y número de puerto del cliente / [ENG] Will hold the client's IP address and port number */
	unsigned int sin_size = sizeof(struct sockaddr_in);

	/* [ESP] Se espera por conexiones , / [ENG] Wait for connections*/
	if ((newfd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size)) == -1)
	{
		fprintf(stderr, "Error en función accept. Código de error %s\n", strerror(newfd));
		return -1;
	}
	else
	{
		printf  ("server:  conexión desde:  %s\n", inet_ntoa(their_addr.sin_addr));
		return newfd;
	}
}
