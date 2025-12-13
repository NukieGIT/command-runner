#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>

#include "csvparser.h"
#include "server.h"
#include "error.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "ERROR, no port provided\n");
        exit(1);
    }

    size_t row = 0;
    size_t col = 1;
    const char *filename = "/mnt/c/Users/Nuk/CLionProjects/ShateriumConnector/test.csv";
    struct CSVFile *csv = csv_init(filename, (struct CSVConfig){ .delimiter = ',', .has_header = true });
    if (csv == NULL) {
        printf("ERROR could not initialize CSV file");
        exit(1);
    }

    const char *field = csv_read_at(csv, row, col);
    if (field == NULL) {
        csv_close(csv);
        printf("ERROR could not read field from CSV file");
        exit(1);
    }
    printf("Field at row %zu, col %zu: %s\n", row, col, field);
    free(field);
    csv_close(csv);

    // errno = 0;
    // char *endptr = NULL;
    // long portval = strtol(argv[1], &endptr, 10);
    // if (errno == ERANGE || endptr == argv[1] || *endptr != '\0' || portval < 1 || portval > 65535) {
    //     error("ERROR invalid port number");
    // }
    // int portno = (int) portval;
    //
    // return start_server(portno);
}
