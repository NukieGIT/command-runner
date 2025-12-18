#pragma once
#include <stdbool.h>
#include <stdio.h>

struct Command {
    unsigned char id;
    char* command;
    bool should_return_output;
};

bool command_runner_init(const char *data_path);

ssize_t run_command(unsigned char id, char **results, size_t *results_size);

