#pragma once
#include <sys/types.h>

int start_server(int port);
void handle_client(int sock);

