
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_HOST "c-server"
#define SERVER_PORT "5001"
#define BUFFER_SIZE 512

void display_header(const char *username) {
    printf("\n=======================================================\n");
    printf("              EV CHARGING SYSTEM\n");
    printf("                 USER DASHBOARD\n");
    printf("=======================================================\n\n");
    printf("  Welcome, %s!\n", username);
    printf("  Server       : C Server\n");
    printf("  Connection   : CONNECTED\n");
    printf("\n-------------------------------------------------------\n");
}

void display_menu(void) {
    printf("                    MAIN MENU\n");
    printf("-------------------------------------------------------\n");
    printf("  [1]  Start Charging\n");
    printf("  [2]  Check Charging Status\n");
    printf("  [3]  Stop Charging\n");
    printf("  [4]  View Reward Points\n");
    printf("  [5]  Exit\n");
    printf("-------------------------------------------------------\n");
    printf("  Charging Rate : RM0.70 / 30 seconds\n");
    printf("  Reward Points : 0.2 / 30 seconds\n");
    printf("=======================================================\n");
}

void display_response(char *response, const char *choice,
                      const char *username) {
    printf("\n=======================================================\n");

    if (strncmp(response, "ERROR:", 6) == 0) {
        printf("                    ERROR\n");
        printf("=======================================================\n\n");
        printf("  %s\n", response);
    }
    else if (choice[0] == '1') {
        printf("               CHARGING SESSION\n");
        printf("=======================================================\n\n");
        printf("  Username       : %s\n", username);
        printf("  Action         : START\n");
        printf("  Status         : ACTIVE\n");
        printf("\n-------------------------------------------------------\n");
        printf("  Charging Rate  : RM0.70 / 30 seconds\n");
        printf("  Reward Points  : 0.2 / 30 seconds\n");
        printf("\n  Charging session started successfully!\n");
    }
    else if (choice[0] == '2') {
        printf("                CHARGING STATUS\n");
        printf("=======================================================\n\n");

        char *token = strtok(response, "|");
        while (token != NULL) {
            printf("  %s\n", token);
            token = strtok(NULL, "|");
        }
    }
    else if (choice[0] == '3') {
        printf("                 SESSION SUMMARY\n");
        printf("=======================================================\n\n");

        char *token = strtok(response, "|");
        while (token != NULL) {
            printf("  %s\n", token);
            token = strtok(NULL, "|");
        }

        printf("\n-------------------------------------------------------\n");
        printf("       Thank you for using our service!\n");
    }
    else if (choice[0] == '4') {
        char *points = strstr(response, "Total points:");

        printf("                  REWARD SUMMARY\n");
        printf("=======================================================\n\n");
        printf("  Username          : %s\n", username);
        printf("\n-------------------------------------------------------\n");
        printf("                  TOTAL REWARDS\n");
        printf("-------------------------------------------------------\n");

        if (points != NULL) {
            points += strlen("Total points:");
            while (*points == ' ') points++;
            printf("\n                       %s\n", points);
        } else {
            printf("\n  %s\n", response);
        }

        printf("                      POINTS\n");
        printf("\n-------------------------------------------------------\n");
        printf("  Keep charging to earn more reward points!\n");
    }
    else {
        printf("                  SERVER RESPONSE\n");
        printf("=======================================================\n\n");
        printf("  %s\n", response);
    }

    printf("\n=======================================================\n");
}

int send_all(int sock, const char *message) {
    size_t total = 0;
    size_t length = strlen(message);

    while (total < length) {
        ssize_t n = send(sock, message + total, length - total, 0);
        if (n <= 0) return 0;
        total += n;
    }

    return 1;
}

int receive_response(int sock, char *response, size_t size) {
    size_t total = 0;

    while (total < size - 1) {
        char ch;
        ssize_t n = recv(sock, &ch, 1, 0);

        if (n <= 0) return 0;

        if (ch == '\n') break;

        response[total++] = ch;
    }

    response[total] = '\0';
    return 1;
}

int main(void) {
    char username[101];
    char command[160];
    char response[BUFFER_SIZE];

    printf("\n=======================================================\n");
    printf("              EV CHARGING SYSTEM\n");
    printf("                  C CLIENT\n");
    printf("=======================================================\n");

    printf("\n  Enter username: ");

    if (!fgets(username, sizeof(username), stdin)) return 1;

    username[strcspn(username, "\r\n")] = '\0';

    if (strlen(username) == 0 || strchr(username, '|') ||
        strchr(username, '\'') || strchr(username, '\\')) {
        printf("\n  ERROR: Invalid username.\n");
        return 1;
    }

    struct addrinfo hints = {0}, *result = NULL;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(SERVER_HOST, SERVER_PORT, &hints, &result) != 0 ||
        result == NULL) {
        fprintf(stderr, "\n  ERROR: Cannot resolve C Server.\n");
        return 1;
    }

    int sock = socket(result->ai_family, result->ai_socktype, 0);

    if (sock < 0) {
        perror("socket");
        freeaddrinfo(result);
        return 1;
    }

    if (connect(sock, result->ai_addr, result->ai_addrlen) < 0) {
        perror("connect");
        freeaddrinfo(result);
        close(sock);
        return 1;
    }

    freeaddrinfo(result);

    while (1) {
        display_header(username);
        display_menu();

        char choice[16];

        printf("\n  Please select an option (1-5): ");

        if (!fgets(choice, sizeof(choice), stdin)) break;

        choice[strcspn(choice, "\r\n")] = '\0';

        const char *action = NULL;

        if (!strcmp(choice, "1")) action = "START";
        else if (!strcmp(choice, "2")) action = "STATUS";
        else if (!strcmp(choice, "3")) action = "STOP";
        else if (!strcmp(choice, "4")) action = "POINTS";
        else if (!strcmp(choice, "5")) {
            printf("\n=======================================================\n");
            printf("       Thank you for using our service!\n");
            printf("                  GOODBYE!\n");
            printf("=======================================================\n\n");
            break;
        }
        else {
            printf("\n  ERROR: Please choose an option from 1 to 5.\n");
            printf("\n  Press Enter to continue...");
            getchar();
            continue;
        }

        snprintf(command, sizeof(command), "%s|%s\n", action, username);

        if (!send_all(sock, command)) {
            printf("\n  ERROR: Could not send request to server.\n");
            break;
        }

        if (!receive_response(sock, response, sizeof(response))) {
            printf("\n  ERROR: Server disconnected.\n");
            break;
        }

        display_response(response, choice, username);

        printf("\n  Press Enter to return to the main menu...");
        getchar();
    }

    close(sock);
    return 0;
}

