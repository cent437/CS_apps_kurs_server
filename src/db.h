#include <map>
#include <sqlite3.h>
#include <string>
class Database {
	std::map<std::string, std::string> config;
	std::map<std::string, std::string> query_result;
	char dump_path[0x400] = {0};
	char users_path[0x400];
	sqlite3 *db;

  public:
	Database(const char *config);
	~Database();

	std::map<std::string, std::string> &GetConfig();
	void SQL_Query(const char *query);
	void SQL_DumpDB();
	std::map<std::string, std::string> &Get_QueryResult();
	static int Callback(void *data, int argc, char **argv, char **azColName);
	char *Get_DB_Dump();
	char *Get_Users_Dump();
};