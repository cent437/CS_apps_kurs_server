#include "api.h"
#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <endian.h>
#include <err.h>
#include <netinet/in.h>
#include <string>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

Server::Server(uint16_t port, uint16_t user_capacity) {
	struct sockaddr_in *remote_ip =
		(struct sockaddr_in *)malloc(sizeof(struct sockaddr_in));
	char ip_str[INET_ADDRSTRLEN] = {0};
	if ((this->listen_sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		err(EXIT_FAILURE, "socket");
	}

	if ((this->addr = (struct sockaddr_in *)malloc(
			 sizeof(struct sockaddr_in))) == NULL) {
		err(EXIT_FAILURE, "malloc");
	}
	if ((remote_ip = (struct sockaddr_in *)malloc(
			 sizeof(struct sockaddr_in))) == NULL) {
		err(EXIT_FAILURE, "malloc");
	}
	this->addr->sin_family = AF_INET;
	this->addr->sin_addr.s_addr = INADDR_ANY;
	this->addr->sin_port = htons(port);
	this->user_capacity = user_capacity;
	int opt = 1;
	socklen_t addr_len = sizeof(struct sockaddr_in);

	if ((this->client_sockets = (int32_t *)malloc(
			 sizeof(int32_t) * this->user_capacity)) == NULL) {
		err(EXIT_FAILURE, "malloc");
	}

	if (setsockopt(this->listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt,
				   sizeof(opt)) == -1) {
		err(EXIT_FAILURE, "setsockopt");
	}
	if (bind(this->listen_sock, (struct sockaddr *)addr, sizeof(sockaddr_in)) ==
		-1) {
		err(EXIT_FAILURE, "bind");
	}
	listen(this->listen_sock, 10);
	fd_set readfds;
	Packet request = {0}, answer = {0};
	printf("Server started\nPort: %u\n", port);
	while (1) {
		FD_ZERO(&readfds);
		FD_SET(this->listen_sock, &readfds);
		int max_fd = this->listen_sock;
		for (size_t i = 0; i < this->user_capacity; ++i) {
			int sd = client_sockets[i];
			if (sd > 0)
				FD_SET(sd, &readfds);
			if (sd > max_fd)
				max_fd = sd;
		}
		int activity = select(max_fd + 1, &readfds, NULL, NULL, NULL);
		if (activity < 0) {
			perror("select");
			break;
		}
		if (FD_ISSET(this->listen_sock, &readfds)) {
			int new_sock = accept(this->listen_sock,
								  (struct sockaddr *)this->addr, &addr_len);

			getpeername(new_sock, (struct sockaddr *)remote_ip, &addr_len);
			inet_ntop(AF_INET, &remote_ip->sin_addr, ip_str, sizeof(ip_str));

			for (size_t i = 0; i < user_capacity; ++i) {
				if (client_sockets[i] == 0) {
					client_sockets[i] = new_sock;
					break;
				}
			}
		}
		for (size_t i = 0; i < user_capacity; ++i) {
			int sd = client_sockets[i];
			if (sd > 0 && FD_ISSET(sd, &readfds)) {
				this->bytes_received = recv(sd, &request, sizeof(Packet), 0);
				printf("Message from %s:%u -> %s\n", ip_str,
					   ntohs(remote_ip->sin_port), request.buffer);
				if (this->bytes_received <= 0) {
					close(sd);
					client_sockets[i] = 0;
				} else {
					strcpy((char *)answer.buffer, "furry_yob");
					answer.flag = ProtoFlags::MT_CONNECT;
					this->bytes_sent = send(sd, &answer, sizeof(Packet), 0);
					printf("bytes sent = %d\n", bytes_sent);
				}
			}
		}
		memset(&request, 0, sizeof(Packet));
		memset(&answer, 0, sizeof(Packet));
	}
	close(this->listen_sock);
	free(this->addr);
	free(this->client_sockets);
}
