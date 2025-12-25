cmake_minimum_required(VERSION 3.22.1)
project(CommandRunner C)

set(CMAKE_C_STANDARD 11)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/command_runner.csv ${CMAKE_CURRENT_BINARY_DIR} COPYONLY)

add_executable(CommandRunner
        main.c
        server.c
        csvparser.c
        csvparser.h
        command_runner.c
        command_runner.h
)
