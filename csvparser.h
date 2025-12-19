#pragma once
#include <stdbool.h>
#include <stdio.h>

struct CSVDimensions {
    ssize_t rows;
    ssize_t cols;
};

struct CSVConfig {
    char delimiter;
    bool has_header;
};

struct CSVFile {
    FILE *file;
    long int data_start_pos;
    struct CSVDimensions dimensions;
    struct CSVConfig config;
};

struct CSVFile *csv_init(const char *filepath, struct CSVConfig config);

void csv_close(struct CSVFile *csv);

struct CSVDimensions csv_get_dimensions(struct CSVFile *csv);

char *csv_read_at(const struct CSVFile *csv, size_t row, size_t col);

char **csv_parse_line(const char *line, char delim, size_t cols);
