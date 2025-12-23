#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "command_runner.h"
#include "server.h"

int main(const int argc, char *argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    if (argc < 3) {
        fprintf(stderr, "Port or path to Command Runner CSV not provided\n");
        fprintf(stderr, "Usage: %s <port> <command_runner_csv_path>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    errno = 0;
    char *endptr = NULL;
    long portval = strtol(argv[1], &endptr, 10);
    if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || portval < 1 || portval > 65535) {
        perror("Invalid port number");
    }
    const int portno = (int) portval;

    command_runner_init(argv[2]);

    return start_server(portno);
}
