#include "db.h"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <err.h>
#include <exception>
#include <iostream>
#include <map>
#include <mysql/mysql.h>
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
	if ((this->connector = mysql_init(nullptr)) == nullptr) {
		perror("mysql_init");
		exit(EXIT_FAILURE);
	}
	if (mysql_real_connect(
			connector, this->config["Server"].c_str(),
			this->config["Uid"].c_str(), this->config["Pwd"].c_str(),
			this->config["Database"].c_str(),
			atoi(this->config["Port"].c_str()), nullptr, 0) == nullptr) {
		perror("mysql_real_connect");
		exit(EXIT_FAILURE);
	}
	std::cout << "Successfully connected to the SQL server\n";
}
Database::~Database() {}

void Database::SQL_Query(const char *query) {
	if (mysql_query(this->connector, query)) {
		throw mysql_error(this->connector);
	}
}
void Database::SQL_DumpDB() {
	char cmd[0x1000] = {0};
	sprintf(this->dump_path, "./%s_dump.sql", config["Database"].c_str());
	sprintf((char *)cmd,
			"mariadb-dump --single-transaction --routines --triggers "
			"--databases -h %s -u "
			"%s -p\"%s\" %s"
			" > ./%s_dump.sql",
			config["Server"].c_str(), config["Uid"].c_str(),
			config["Pwd"].c_str(), config["Database"].c_str(),
			config["Database"].c_str());
	std::system(cmd);
}

