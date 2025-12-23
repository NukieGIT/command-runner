#include "command_runner.h"

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "csvparser.h"

static struct CSVFile *command_runner_data_csv = NULL;

static struct Command *get_command_by_id(unsigned char id);

bool command_runner_init(const char *data_path) {
    command_runner_data_csv = csv_init(data_path, (struct CSVConfig){.delimiter = ',', .has_header = true});
    return command_runner_data_csv != NULL;
}

ssize_t run_command(const unsigned char id, char **results, size_t *results_size) {
    struct Command *cmd = get_command_by_id(id);
    if (cmd == NULL) {
        fprintf(stderr, "Could not find command with id: %u\n", id);
        return -1;
    }

    FILE *pipe = popen(cmd->command, "r");
    if (pipe == NULL) {
        fprintf(stderr, "popen failed for command: %s with id: %u\n", cmd->command, cmd->id);
        free(cmd->command);
        cmd->command = NULL;
        free(cmd);
        cmd = NULL;

        return -1;
    }

    char buffer[256];
    char *result = malloc(1);
    size_t len = 0;
    if (result == NULL) {
        fprintf(stderr, "malloc failed for result\n");
    } else {
        result[0] = '\0';

        while (fgets(buffer, sizeof buffer, pipe) != NULL) {
            const size_t s = strlen(buffer);
            char *tmp = realloc(result, len + s + 1);
            if (tmp == NULL) {
                fprintf(stderr, "realloc failed for result\n");
                free(result);
                result = NULL;
                len = 0;
                break;
            }
            result = tmp;
            memcpy(result + len, buffer, s + 1);
            len += s;
        }
    }

    if (cmd->should_return_output) {
        *results = result;
        *results_size = len;
        printf("================ Command Output (ID: %u) ================\n", cmd->id);
        printf("Command value: %s\n", cmd->command);
        printf("%s\n", result);
        printf("=========================================================\n");
    } else {
        printf("================ Command Output (ID: %u) ================\n", cmd->id);
        printf("Command value: %s\n", cmd->command);
        printf("%s\n", result);
        printf("=========================================================\n");
        free(result);
        result = NULL;
    }

    free(cmd->command);
    cmd->command = NULL;
    free(cmd);
    cmd = NULL;

    return pclose(pipe);
}

static struct Command *get_command_by_id(const unsigned char id) {
    if (command_runner_data_csv == NULL) {
        fputs("command_runner_data_csv is NULL", stderr);
        return NULL;
    }

    for (int i = 0; i < command_runner_data_csv->dimensions.rows; ++i) {
        const char *field_id_str = csv_read_at(command_runner_data_csv, i, 0);
        if (field_id_str == NULL) {
            fprintf(stderr, "Could not read id field at row: %d\n", i);
            continue;
        }

        char *endptr = NULL;
        const long field_id_long = strtol(field_id_str, &endptr, 10);

        if (endptr == field_id_str || *endptr != '\0' || field_id_long < 0 || field_id_long > 255) {
            fprintf(stderr, "Invalid id field at row: %d\n", i);
            continue;
        }
        free((void *) field_id_str);
        field_id_str = NULL;

        const unsigned char field_id = (unsigned char) field_id_long;
        if (field_id != id) {
            continue;
        }

        const char *command_str = csv_read_at(command_runner_data_csv, i, 1);
        if (command_str == NULL) {
            fprintf(stderr, "Could not read command field at row: %d\n", i);
            continue;
        }

        const char *should_return_output_str = csv_read_at(command_runner_data_csv, i, 2);
        if (should_return_output_str == NULL) {
            free((void *) command_str);
            command_str = NULL;
            fprintf(stderr, "Could not read should_return_output field at row: %d\n", i);
            continue;
        }

        struct Command *cmd = malloc(sizeof(struct Command));
        cmd->id = field_id;
        cmd->command = strdup(command_str);
        cmd->should_return_output = strcmp(should_return_output_str, "true") == 0;

        free((void *) command_str);
        command_str = NULL;
        free((void *) should_return_output_str);
        should_return_output_str = NULL;

        return cmd;
    }
    return NULL;
}
