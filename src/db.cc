#include "db.h"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <err.h>
#include <iostream>
#include <map>
#include <sqlite3.h>
#include <utility>
#include <vector>
std::map<std::string, std::string>& Database::GetConfig() {
	return this->config;
}

Database::Database(const char *config) {
	FILE *file_config;
	std::vector<std::string> v;
	if ((file_config = fopen(config, "r")) == NULL) {
		err(EXIT_FAILURE, "fopen: %s", config);
	}
	char params[0x400] = {0}, *str, *key, *value;
	fread(params, sizeof(char), sizeof(params), file_config);
	fclose(file_config);
	str = strtok(params, "\n");
	v.push_back(str);
	while ((str = strtok(NULL, "\n")) != NULL) {
		v.push_back(str);
	}
	for (auto i : v) {
		key = strtok((char *)i.c_str(), "=");
		value = strtok(NULL, "=");
		this->config[key] = value;
	}
	strcpy(this->dump_path, this->config["Database"].c_str());
	if (sqlite3_open(this->config["Database"].c_str(), &this->db) !=
		SQLITE_OK) {
		fprintf(stderr, "sqlite3_open: %s", sqlite3_errmsg(this->db));
		exit(EXIT_FAILURE);
	}
	std::cout << "Successfully connected to the SQL server\n";
}
Database::~Database() {}
int Database::Callback(void *data, int argc, char **argv, char **azColName) {
	Database *self = static_cast<Database *>(data);
	for (int i = 0; i < argc; i++) {
		std::cout << azColName[i] << " = " << (argv[i] ? argv[i] : "NULL")
				  << " | ";
		self->query_result[azColName[i]] = (char *)(argv[i] ? argv[i] : "NULL");
	}
	std::cout << "\n";
	return 0; // Возврат ненулевого значения прервет выполнение запроса
}
std::map<std::string, std::string> &Database::Get_QueryResult() {
	return this->query_result;
}

void Database::SQL_Query(const char *query) {
	char *error = nullptr;

	if (sqlite3_exec(this->db, query, &Database::Callback, this, &error) !=
		SQLITE_OK) {
		throw error;
		sqlite3_free(error);
	}
}
char *Database::Get_DB_Dump() { return this->dump_path; }
char *Database::Get_Users_Dump() { return this->users_path; }
void get_formatted_time(char *time_str) {

	time_t now = time(NULL);
	struct tm *t = localtime(&now);
	sprintf(time_str, "%04d%02d%02d_%02d%02d%02d", t->tm_year + 1900,
			t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
}
void Database::SQL_DumpDB() {
	char cmd[0x1000] = {0};
	char time_str[64] = {0};
	get_formatted_time(time_str);
	sprintf(this->dump_path, "%s_%s.sql", config["Database"].c_str(), time_str);
	sprintf(this->users_path, "%s_users_%s.sql", config["Database"].c_str(),
			time_str);
	sprintf((char *)cmd, "./dump_db.sh %s %s %s %s > %s",
			config["Server"].c_str(), config["Uid"].c_str(),
			config["Pwd"].c_str(), config["Database"].c_str(), this->dump_path);
	std::system(cmd);
}

