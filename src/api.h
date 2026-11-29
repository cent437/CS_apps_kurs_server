#include <cstdint>
enum class ProtoFlags : uint8_t {
	MT_NOP = 0x00,
	MT_CONNECT = 0x01,
	MT_DISCONNECT = 0x02,
	MT_SYNC = 0x03
};
/* Протокольный пакет. */
typedef struct Packet {
	int8_t buffer[0x1000] = {0};
	ProtoFlags flag = ProtoFlags::MT_NOP;

} Packet;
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