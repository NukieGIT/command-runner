#include "csvparser.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

struct CSVFile *csv_init(const char *filepath, const struct CSVConfig config) {
    FILE *file = fopen(filepath, "r");
    if (file == NULL) {
        fprintf(stderr, "ERROR could not open file %s: %s\n", filepath, strerror(errno));
        return NULL;
    }

    struct CSVFile *csv = malloc(sizeof(struct CSVFile));
    if (csv == NULL) {
        printf("Could not allocate memory for CSVFile\n");
        fclose(file);
        return NULL;
    }

    csv->file = file;
    csv->config = config;
    csv->dimensions = csv_get_dimensions(csv);
    return csv;
}

void csv_close(struct CSVFile *csv) {
    if (!csv) return;
    if (csv->file) fclose(csv->file);
    free(csv);
}

struct CSVDimensions csv_get_dimensions(struct CSVFile *csv) {
    const struct CSVDimensions err = { .rows = -1, .cols = -1 };
    if (csv == NULL || csv->file == NULL) {
        return err;
    }

    FILE *file = csv->file;

    const long original_pos = ftell(file);
    if (original_pos == -1) {
        return err;
    }

    fseek(file, 0, SEEK_SET);
    if (csv->config.has_header) {
        int c;
        do { c = fgetc(file); } while (c != '\n' && c != EOF);
    }
    csv->data_start_pos = ftell(file);
    if (csv->data_start_pos == -1) {
        fseek(file, original_pos, SEEK_SET);
        return err;
    }

    size_t cols = 0;
    size_t rows = 0;

    char *line = NULL;
    size_t n = 0;
    const ssize_t len = getline(&line, &n, file);
    if (len < 0) {
        // EOF or error
        free(line);
        line = NULL;
        // Empty file after header => zero rows/cols if EOF, else error
        if (feof(file)) {
            fseek(file, original_pos, SEEK_SET);
            const struct CSVDimensions d0 = { .rows = 0, .cols = 0 };
            return d0;
        }
        fseek(file, original_pos, SEEK_SET);
        perror("Error reading file");
        return err;
    }

    const char delim = csv->config.delimiter != 0 ? csv->config.delimiter : ',';
    for (const char *p = line; *p != '\0' && *p != '\n' && *p != '\r'; ++p) {
        if (*p == delim) cols++;
    }
    cols = cols + 1; // fields = delimiters + 1
    rows = 1;        // first data row read

    while (getline(&line, &n, file) >= 0) {
        rows++;
    }

    free(line);
    line = NULL;

    fseek(file, original_pos, SEEK_SET);

    const struct CSVDimensions d = { .rows = rows, .cols = cols };
    return d;
}

char *csv_read_at(const struct CSVFile *csv, const size_t row, const size_t col) {
    if (row > csv->dimensions.rows || col > csv->dimensions.cols) {
        printf("Error: requested row %zu or column %zu out of bounds\n", row, col);
        return NULL;
    }

    FILE *file = csv->file;

    fseek(file, csv->data_start_pos, SEEK_SET);
    const char delim = csv->config.delimiter != 0 ? csv->config.delimiter : ',';

    char *line = NULL;
    size_t n = 0;
    for (int i = 0; i < row + 1; ++i) {
        const ssize_t len = getline(&line, &n, file);
        if (len < 0) {
            printf("Error reading row %d\n", i);
            free(line);
            line = NULL;
            return NULL;
        }
    }

    char **fields = csv_parse_line(line, delim, csv->dimensions.cols);
    free(line);
    line = NULL;

    char *field;
    strcpy(field, fields[col]);
    for (size_t j = 0; j < csv->dimensions.cols; ++j) {
        free(fields[j]);
    }
    free(fields);
    fields = NULL;

    return field;
}

// I forgot strtok exists lmao
// Max field size of 1024
char **csv_parse_line(const char *line, const char delim, const size_t cols) {
    char **fields = malloc(sizeof(char *) * cols);
    char field_buf[1024];
    size_t field_idx = 0;
    size_t buff_idx = 0;
    for (const char *p = line; *p != '\0' && *p != '\n' && *p != '\r'; p++) {
        field_buf[buff_idx++] = *p;
        if (*p == delim) {
            field_buf[buff_idx - 1] = '\0';
            fields[field_idx] = malloc(sizeof(char) * buff_idx);
            strcpy(fields[field_idx], field_buf);
            field_idx++;
            buff_idx = 0;
        }
    }

    field_buf[buff_idx] = '\0';
    fields[field_idx] = malloc(sizeof(char) * (buff_idx + 1));
    strcpy(fields[field_idx], field_buf);
    return fields;
}