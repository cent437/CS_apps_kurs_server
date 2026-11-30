#include <cstdint>
enum class ProtoFlags : uint8_t {
	MT_NOP = 0x00,
	MT_CONNECT = 0x01,
	MT_REFUSE = 0x02,
	MT_SYNC = 0x03,
	MT_ADD = 0x04,
	MT_SEARCH = 0x05,
	MT_EDIT = 0x06
};
/* Протокольный пакет. */
typedef struct Packet {
	int8_t buffer[0x400] = {0};
	ProtoFlags flag = ProtoFlags::MT_NOP;

} Packet;
class Server {
  public:
	/* Запуск сервера на порту port. */
	Server(uint16_t port, uint16_t user_capacity);

  private:
	struct sockaddr_in *addr = nullptr;
	int8_t *buffer = nullptr;
	int32_t listen_sock = 0, *client_sockets = nullptr;
	uint16_t user_capacity = 0;
	int bytes_received = 0, bytes_sent = 0;
};

void *handler(void *lp_param);