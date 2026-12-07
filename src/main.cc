#include "api.h"
#include <cstdio>
int main(int argc, char **argv) {
	if (argc < 2) {
		return 1;
	}
	Server server(argv[1], 65001, 3);
	server.Start();
	return 0;
}