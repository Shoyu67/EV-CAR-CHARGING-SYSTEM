#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_HOST "c-server"
#define SERVER_PORT 5001
#define BUFFER_SIZE 512

int main(void) {
    char username[101], command[160], response[BUFFER_SIZE];
    printf("=== EV Charging System (C Client) ===\n");
    printf("Enter username: ");
    if (!fgets(username, sizeof(username), stdin)) return 1;
    username[strcspn(username, "\r\n")] = '\0';
    if (strlen(username) == 0 || strchr(username, '|')) {
        printf("Invalid username.\n");
        return 1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(SERVER_PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &server.sin_addr) != 1) {
        close(sock); return 1;
    }
    /* Docker service names need DNS resolution; use getaddrinfo below. */
    close(sock);

    struct addrinfo hints = {0}, *result = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(SERVER_HOST, NULL, &hints, &result) != 0 || !result) {
        fprintf(stderr, "Cannot resolve server hostname: %s\n", SERVER_HOST);
        return 1;
    }
    sock = socket(result->ai_family, result->ai_socktype, 0);
    if (sock < 0) { perror("socket"); freeaddrinfo(result); return 1; }
    ((struct sockaddr_in *)result->ai_addr)->sin_port = htons(SERVER_PORT);
    if (connect(sock, result->ai_addr, result->ai_addrlen) < 0) {
        perror("connect"); freeaddrinfo(result); close(sock); return 1;
    }
    freeaddrinfo(result);

    while (1) {
        printf("\n1. Start charging\n2. Check status\n3. Stop charging\n4. Check total points\n5. Exit\nChoose: ");
        char choice[16];
        if (!fgets(choice, sizeof(choice), stdin)) break;
        choice[strcspn(choice, "\r\n")] = '\0';
        const char *action = NULL;
        if (!strcmp(choice, "1")) action = "START";
        else if (!strcmp(choice, "2")) action = "STATUS";
        else if (!strcmp(choice, "3")) action = "STOP";
        else if (!strcmp(choice, "4")) action = "POINTS";
        else if (!strcmp(choice, "5")) break;
        else { printf("Choose 1-5.\n"); continue; }

        snprintf(command, sizeof(command), "%s|%s\n", action, username);
        if (send(sock, command, strlen(command), 0) < 0) {
            perror("send"); break;
        }
        ssize_t n = recv(sock, response, sizeof(response) - 1, 0);
        if (n <= 0) { printf("Server disconnected.\n"); break; }
        response[n] = '\0';
        printf("%s", response);
    }
    close(sock);
    return 0;
}
