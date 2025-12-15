cmake_minimum_required(VERSION 3.22.1)
project(ShateriumConnector C)

set(CMAKE_C_STANDARD 11)

add_executable(ShateriumConnector
    main.c
    server.c
    error.c
        csvparser.c
        csvparser.h
        command_runner.c
        command_runner.h
)
