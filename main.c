#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include "server.h"
#include "error.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "ERROR, no port provided\n");
        exit(1);
    }

    errno = 0;
    char *endptr = NULL;
    long portval = strtol(argv[1], &endptr, 10);
    if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || portval < 1 || portval > 65535) {
        error("ERROR invalid port number");
    }
    int portno = (int) portval;

    return start_server(portno);
}
