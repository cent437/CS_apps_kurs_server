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
