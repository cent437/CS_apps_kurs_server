#include <map>
#include <mysql/mysql.h>
#include <string>
class Database {
	std::map<std::string, std::string> config;
	char dump_path[0x400] = {0};
	MYSQL *connector;
	MYSQL_RES *result;
	MYSQL_ROW *row;

  public:
	Database(const char *config);
	~Database();

	std::map<std::string, std::string> &GetConfig();
	void SQL_Query(const char *query);
	void SQL_DumpDB();
	char *Get_DumpPath();
};