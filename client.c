
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <unistd.h>
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netdb.h>
    #include <errno.h>

    static int client_error = 0;
    static int request_sent = 0;

    int create_socket_and_connect(const char *hostname) {
        struct addrinfo hints, *result = NULL, *p;
        int sockfd = -1;
        int status;

        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;

        status = getaddrinfo(hostname, "80", &hints, &result);

        if (status != 0) {
            fprintf(stderr, "Error resolving hostname: %s\n",
                    gai_strerror(status));
            client_error = 1;
            return -1;
        }

        for (p = result; p != NULL; p = p->ai_next) {
            sockfd = socket(p->ai_family, p->ai_socktype,
                            p->ai_protocol);

            if (sockfd == -1)
                continue;

            if (connect(sockfd, p->ai_addr, p->ai_addrlen) == 0)
                break;

            close(sockfd);
            sockfd = -1;
        }

        freeaddrinfo(result);

        if (sockfd == -1) {
            fprintf(stderr, "Error: Unable to connect to server %s\n",
                    hostname);
            client_error = 1;
            return -1;
        }

        return sockfd;
    }

    void send_http_get_request(int sockfd, const char *hostname,
                            const char *path) {
        char request[2048];

        int len = snprintf(request, sizeof(request),
                        "GET %s HTTP/1.1\r\n"
                        "Host: %s\r\n"
                        "Connection: close\r\n"
                        "\r\n",
                        path, hostname);

        if (len < 0 || (size_t)len >= sizeof(request)) {
            fprintf(stderr, "Error: HTTP request is too long\n");
            client_error = 1;
            return;
        }

        size_t total = (size_t)len;
        size_t sent = 0;

        while (sent < total) {
            ssize_t n = send(sockfd, request + sent,
                            total - sent, 0);

            if (n < 0 && errno == EINTR)
                continue;

            if (n <= 0) {
                perror("Error sending HTTP GET request");
                client_error = 1;
                return;
            }

            sent += (size_t)n;
        }

        request_sent = 1;
        printf("HTTP GET request sent to %s\n", hostname);
        fflush(stdout);
    }

    void receive_http_response(int sockfd) {
        char buffer[4096];
        ssize_t n;

        while (1) {
            n = recv(sockfd, buffer, sizeof(buffer), 0);

            if (n < 0 && errno == EINTR)
                continue;

            if (n < 0) {
                perror("Error receiving HTTP response");
                client_error = 1;
                return;
            }

            if (n == 0)
                break;

            if (fwrite(buffer, 1, (size_t)n, stdout) != (size_t)n) {
                fprintf(stderr, "Error: Unable to print server response\n");
                client_error = 1;
                return;
            }
        }

        fflush(stdout);
    }

    void interact_with_server(const char *hostname, const char *path) {
        printf("Interacting with server %s...\n", hostname);
        fflush(stdout);

        int sockfd = create_socket_and_connect(hostname);

        if (sockfd == -1)
            return;

        send_http_get_request(sockfd, hostname, path);

        if (request_sent && !client_error)
            receive_http_response(sockfd);

        close(sockfd);
    }

    int main(int argc, char *argv[]) {
        if (argc < 2 || argc > 3) {
            fprintf(stderr, "Usage: %s <hostname-or-IP> [path]\n",
                    argv[0]);
            return 1;
        }

        const char *hostname = argv[1];
        const char *path = (argc == 3) ? argv[2] : "/";

        if (hostname[0] == '\0' ||
            path[0] != '/' ||
            strchr(hostname, '\r') != NULL ||
            strchr(hostname, '\n') != NULL ||
            strchr(path, '\r') != NULL ||
            strchr(path, '\n') != NULL) {
            fprintf(stderr, "Error: Invalid hostname or path\n");
            return 1;
        }

        interact_with_server(hostname, path);

        return client_error ? 1 : 0;
    }
