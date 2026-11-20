#include <cstdint>

/* Отправка сообщения пользователю. */
void send_to(const char *message);

/* Отправка сообщения всем. */
void send_all(const char *message);

class Server {
  public:
	/* Запуск сервера на порту port. */
	Server(uint16_t port, uint16_t user_capacity);

  private:
	struct sockaddr_in *addr = nullptr;
	int8_t *buffer = nullptr;
	int32_t listen_sock = 0, *client_sockets = nullptr;
	uint16_t user_capacity = 0;
};

void *handler(void *lp_param);