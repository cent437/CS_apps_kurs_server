#include "api.h"
#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <bits/types/struct_timeval.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <endian.h>
#include <err.h>
#include <netinet/in.h>

#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
Database *Server::db;
char Server::db_conf[256] = {0};
Server::Server(char *db_conf, uint16_t port, uint16_t user_capacity) {

	if ((this->listen_sock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		err(EXIT_FAILURE, "socket");
	}

	if ((this->addr = (struct sockaddr_in *)malloc(
			 sizeof(struct sockaddr_in))) == NULL) {
		err(EXIT_FAILURE, "malloc");
	}
	db = new Database(db_conf);
	this->addr->sin_family = AF_INET;
	this->addr->sin_addr.s_addr = INADDR_ANY;
	this->addr->sin_port = htons(port);
	this->user_capacity = user_capacity;
	int opt = 1;

	strcpy(this->db_conf, db_conf);
	/* Выделение памяти под пул клиентских сокетов. */
	if ((this->client_sockets =
			 (int32_t *)calloc(sizeof(int32_t), this->user_capacity)) == NULL) {
		err(EXIT_FAILURE, "malloc");
	}
	/* Установка параметров сокета. */
	if (setsockopt(this->listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt,
				   sizeof(opt)) == -1) {
		err(EXIT_FAILURE, "setsockopt");
	}

	/* Ассоциация сокета с IP-адресом и портом. */
	if (bind(this->listen_sock, (struct sockaddr *)addr, sizeof(sockaddr_in)) ==
		-1) {
		err(EXIT_FAILURE, "bind");
	}
	listen(this->listen_sock, 10);

	printf("Server started\nPort: %u\n", port);
}

void Server::Start() {
	char ip_str[INET_ADDRSTRLEN] = {0};

	/* Дескрипторы сокетов. */
	fd_set readfds;
	Packet request = {0}, answer = {0};

	/* Структура IP-адреса подключенного клиента. */
	struct sockaddr_in *remote_ip = NULL;
	socklen_t addr_len = sizeof(struct sockaddr_in);
	if ((remote_ip = (struct sockaddr_in *)malloc(
			 sizeof(struct sockaddr_in))) == NULL) {
		err(EXIT_FAILURE, "malloc");
	}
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
				Packet response = {0};
				Server::bytes_received = recv(sd, &request, sizeof(Packet), 0);
				printf("Message from %s:%u -> %s\n", ip_str,
					   ntohs(remote_ip->sin_port), request.buffer);
				if (bytes_received <= 0) {
					close(sd);
					client_sockets[i] = 0;
				} else {
					HandlePacket(&request, sd);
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
void Server::HandleException(char *ex) {}
void Server::HandlePacket(Packet *p, int sock) {

	char time_str[64] = {0};
	char namebuff[255] = {0};
	char *username, *passwd, query[0x100] = {0};
	Packet response = {0};

	/* Парсинг полученного запроса. */
	switch (p->flag) {
	case ProtoFlags::MT_SYNC:

		// db->SQL_DumpDB();
		Server::SendPacket(db->Get_DB_Dump(), sock);
		break;
	case ProtoFlags::MT_CONNECT:

		username = strtok(p->buffer, "|");
		passwd = strtok(NULL, "|");
		if (passwd == NULL) {
			passwd = "";
		}
		sprintf(query,
				"SELECT `username`, `password` FROM users WHERE `username` = "
				"\'%s\'",
				username);
		try {
			/* Поиск пользователя в серверной базе данных. */
			db->SQL_Query(query);
			if (strcmp(db->Get_QueryResult()["username"].c_str(), username) !=
				0) {
				/* Отправка пакета с отказом в аутентификации из-за
				 * несуществующего в базе пользователя. */
				sprintf(response.buffer, "Unknown account: %s", username);
				response.flag = ProtoFlags::MT_REFUSE;
				SendPacket(&response, sock);
				break;
			} else if (strcmp(db->Get_QueryResult()["password"].c_str(),
							  passwd) != 0) {

				/* Отправка пакета с отказом в аутентификации из-за
				 * неправильного пароля. */
				sprintf(response.buffer,
						"Incorrect password for account: %s\nPlease try again.",
						username);
				response.flag = ProtoFlags::MT_REFUSE;
				SendPacket(&response, sock);
				break;

			} else {
				/*  Отправка пакета с одобрением аутентификации пользователя. */
				sprintf(response.buffer, "Access approved for %s.", username);
				response.flag = ProtoFlags::MT_CONNECT;
			}
			db->Get_QueryResult().clear();

		} catch (const char *ex) {
			strcpy((char *)response.buffer, ex);
			response.flag = ProtoFlags::MT_REFUSE;
			SendPacket(&response, sock);
			delete db;
			break;
		} catch (char *ex) {
			strcpy((char *)response.buffer, ex);
			response.flag = ProtoFlags::MT_REFUSE;
			SendPacket(&response, sock);
			delete db;
			break;
		}
		SendPacket(&response, sock);
		break;
	case ProtoFlags::MT_PUSH:
		try {
			FetchDB(p->buffer, sock);
		} catch (const char *ex) {
			strcpy((char *)response.buffer, ex);
			response.flag = ProtoFlags::MT_REFUSE;
			SendPacket(&response, sock);
			delete db;
			break;
		}
	case ProtoFlags::MT_DISCONNECT:
		response.flag = ProtoFlags::MT_DISCONNECT;
		SendPacket(&response, sock);
		break;
	}
}

void Server::SendPacket(const char *dumpname, int sock) {
	printf("SEND: \t%s\n", dumpname);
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
	while (1) {
		usleep(500'000);
		if ((bytes_received =
				 recv(sock, buffer, sizeof(buffer), MSG_DONTWAIT)) == -1) {
			break;
		}
		fwrite(buffer, sizeof(char), bytes_received, delta);
	}
	fflush(delta);
	fclose(delta);
	memset(buffer, 0, sizeof(buffer));
	delta = fopen(delta_file, "r");
	while (fscanf(delta, "%1023[^;];", buffer) != EOF) {
		try {
			Server::db->SQL_Query(buffer);
			printf("%s\n", buffer);
		} catch (const char *ex) {
			printf("[ERROR] %s\n", ex);
			throw ex;
		}
		fflush(stdout);
	}
	fclose(delta);
	memset(buffer, 0, sizeof(buffer));
}