#include "server.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ioctl.h>

#include "command_runner.h"

static volatile sig_atomic_t running = 1;

static void handle_shutdown(int signo) {
    running = 0;
}

struct __attribute__((packed)) response {
    uint8_t status;
    uint32_t netlen;
    char payload[];
};

static ssize_t write_all(const int fd, const void *buf, const size_t count) {
    size_t total = 0;
    const char *p = buf;
    while (total < count) {
        const ssize_t n = write(fd, p + total, count - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += (size_t) n;
    }
    return (ssize_t) total;
}

static void send_response(const int sock, const unsigned char status, const char *result, const size_t results_size) {
    const size_t total = sizeof(struct response) + results_size;
    struct response *resp = malloc(total);
    if (!resp) {
        perror("malloc failed");
        return;
    }

    resp->status = status;
    resp->netlen = htonl(results_size);
    if (results_size > 0 && result != NULL)
        memcpy(resp->payload, result, results_size);

    if (write_all(sock, resp, total) != total) {
        perror("Failed to write response");
    }

    free(resp);
}

void handle_client(const int sock) {
    unsigned char id;

    // Reading a single byte is guaranteed because of TCP's byte stream -> no need for read_all helper
    const ssize_t n = read(sock, &id, 1);
    if (n < 0) perror("Failed to read from socket");
    printf("Received command id: %hhu\n", id);

    int bytes_available = 0;
    if (ioctl(sock, FIONREAD, &bytes_available) == -1) {
        perror("ioctl FIONREAD failed");
    } else if (bytes_available > 0) {
        fprintf(stderr, "Warning: %d additional byte(s) pending in socket\n", bytes_available);
    }

    char *result = NULL;
    size_t results_size = 0;
    run_command(id, &result, &results_size);

    unsigned char status = 1;
    if (result == NULL || results_size == 0) status = 0;

    send_response(sock, status, result, results_size);
    free(result);
}

int start_server(const int port) {
    socklen_t clilen;
    struct sockaddr_in serv_addr, cli_addr;

    const int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("Failed to open the socket");
        exit(EXIT_FAILURE);
    }

    // Enable address reuse to avoid 'Address already in use' on restart
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, sizeof(int)) < 0) {
        perror("Failed to set SO_REUSEADDR");
    }

    memset(&serv_addr, 0, sizeof(serv_addr));

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    serv_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) {
        perror("Failed to bind the socket");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    if (listen(sockfd, 5) < 0) {
        perror("Failed to listen on the socket");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    clilen = sizeof(cli_addr);

    struct sigaction sa = {0};
    sa.sa_handler = handle_shutdown;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGINT, &sa, NULL) == -1)
        perror("Failed to set SIGINT handler");
    if (sigaction(SIGTERM, &sa, NULL) == -1)
        perror("Failed to set SIGTERM handler");

    struct sigaction sa_chld = {0};
    sa_chld.sa_handler = SIG_IGN;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_NOCLDWAIT;
    if (sigaction(SIGCHLD, &sa_chld, NULL) == -1) {
        perror("Failed to set SIGCHLD handler");
        exit(EXIT_FAILURE);
    }

    while (running) {
        const int newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);
        if (newsockfd < 0) {
            if (errno == EINTR) continue;
            perror("Failed to accept connection");
            break;
        }
        const int pid = fork();
        if (pid < 0) {
            perror("Failed to fork");
            close(newsockfd);
            continue;
        }
        if (pid == 0) {
            char *client_ip = inet_ntoa(cli_addr.sin_addr);
            printf("Fork child process %d handling client %s\n", getpid(), client_ip);
            close(sockfd);
            handle_client(newsockfd);
            close(newsockfd);
            printf("Child process %d done handling client %s\n", getpid(), client_ip);
            exit(EXIT_SUCCESS);
        }
        close(newsockfd);
    }
    printf("Stopping the server...\n");
    close(sockfd);
    return 0;
}
