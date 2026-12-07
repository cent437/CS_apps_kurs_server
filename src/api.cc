#include "api.h"
#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <bits/types/struct_timeval.h>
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
Server::Server(char *db_conf, uint16_t port, uint16_t user_capacity) {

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
	this->db = new Database(db_conf);
	if ((this->client_sockets =
			 (int32_t *)calloc(sizeof(int32_t), this->user_capacity)) == NULL) {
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
		char namebuff[255] = {0};
		for (size_t i = 0; i < user_capacity; ++i) {
			int sd = client_sockets[i];
			if (sd > 0 && FD_ISSET(sd, &readfds)) {
				Packet response = {0};
				Server::bytes_received = recv(sd, &request, sizeof(Packet), 0);
				printf("Message from %s:%u -> %s\n", ip_str,
					   ntohs(remote_ip->sin_port), request.buffer);
				if (bytes_received <= 0) {
					close(sd);
					client_sockets[i] = 0;
				} else {
					switch (request.flag) {
					case ProtoFlags::MT_SYNC:
						this->db->SQL_DumpDB();
						sprintf(namebuff, "%s_dump.sql",
								this->db->GetConfig()["Database"].c_str());
						Server::SendPacket(namebuff, sd);
						break;
					case ProtoFlags::MT_CONNECT:
						strcpy((char *)response.buffer, "accept");
						response.flag = ProtoFlags::MT_CONNECT;
						SendPacket(&response, sd);
						break;
					case ProtoFlags::MT_PUSH:
						FetchDB(request.buffer, sd);
						break;
					}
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
void Server::SendPacket(const char *dumpname, int sock) {
	int bytes_read = 0, bytes_sent = 0;
	Packet response = {0};
	FILE *f = fopen(dumpname, "r");
	if (f == NULL) {
		perror("fopen");
		return;
	}
	strcpy((char *)response.buffer, dumpname);
	/* Отправка ответа на клиент. */
	response.flag = ProtoFlags::MT_SYNC;
	send(sock, &response, sizeof(Packet), 0);
	/* Отправка дампа серверной БД на клиент. */
	while ((bytes_read = fread(response.buffer, sizeof(char), 1024, f))) {
		bytes_sent = send(sock, response.buffer, bytes_read, 0);
		printf("bytes sent %d\n", bytes_sent);
	}
	fclose(f);
}
void Server::SendPacket(Packet *p, int sock) {
	send(sock, p, sizeof(Packet), 0);
}
void Server::FetchDB(const char *delta_file, int sock) {
	char buffer[1024] = {0};

	int bytes_received;
	FILE *delta = fopen(delta_file, "w+");
	while ((bytes_received =
				recv(sock, buffer, sizeof(buffer), MSG_DONTWAIT)) != -1) {

		fwrite(buffer, sizeof(char), bytes_received, delta);
	}
	fflush(delta);
	fclose(delta);
}