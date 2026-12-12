#include "db.h"
#include <cstdint>
enum class ProtoFlags : uint8_t {
	MT_NOP = 0x00,
	MT_CONNECT = 0x01,
	MT_REFUSE = 0x02,
	MT_SYNC = 0x03,
	MT_PUSH = 0x04,
	MT_DISCONNECT = 0x05
};
/* Протокольный пакет. */
typedef struct Packet {
	char buffer[0x400] = {0};
	ProtoFlags flag = ProtoFlags::MT_NOP;

} Packet;
class Server {
  public:
	/* Запуск сервера на порту port. */
	Server(char *db_conf, uint16_t port, uint16_t user_capacity);
	/* Запуск сервера. */
	void Start();
	/* Отправка ответа на клиент в виде структуры Packet. */
	static void SendPacket(Packet *p, int sock);

	/* Отправка дампа серверной базы данных на клиент. */
	static void SendPacket(const char *dumpname, int sock);
	/* Обработка полученного пакета. */
	static void HandlePacket(Packet *p, int sock);
	static void HandleException(char *ex);
	/* Получение истории изменений на клиентской БД. */
	static void FetchDB(const char *delta_file, int sock);

  private:
	static char db_conf[256];
	struct sockaddr_in *addr = nullptr;
	static Database *db;
	int8_t *buffer = nullptr;
	int32_t listen_sock = 0, *client_sockets = nullptr;
	uint16_t user_capacity = 0;
	int bytes_received, bytes_sent;
};
