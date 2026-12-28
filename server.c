#include <arpa/inet.h>
#include <errno.h>
#include <mysql/mysql.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 5001
#define BUFFER_SIZE 512
#define UPDATE_SECONDS 30

static const char *db_host;
static const char *db_user;
static const char *db_password;
static const char *db_name;

MYSQL *db_connect(void) {
    MYSQL *conn = mysql_init(NULL);
    if (!conn) return NULL;
    if (!mysql_real_connect(conn, db_host, db_user, db_password,
                            db_name, 3306, NULL, 0)) {
        fprintf(stderr, "MySQL connection failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }
    return conn;
}

int db_exec(const char *query) {
    MYSQL *conn = db_connect();
    if (!conn) return 0;
    int ok = mysql_query(conn, query) == 0;
    if (!ok) fprintf(stderr, "MySQL query error: %s\n", mysql_error(conn));
    mysql_close(conn);
    return ok;
}

void *points_updater(void *arg) {
    (void)arg;
    const char *query =
        "UPDATE charging_records SET "
        "points=FLOOR(TIMESTAMPDIFF(SECOND,started_at,NOW())/30)*0.2,"
        "duration_seconds=TIMESTAMPDIFF(SECOND,started_at,NOW()),"
        "amount_rm=FLOOR(TIMESTAMPDIFF(SECOND,started_at,NOW())/30)*0.70,"
        "datetime_stamp=NOW() WHERE status='ACTIVE'";

    while (1) {
        sleep(UPDATE_SECONDS);
        db_exec(query);
    }
    return NULL;
}

void send_text(int fd, const char *text) {
    char out[BUFFER_SIZE];
    snprintf(out, sizeof(out), "%s\n", text);
    send(fd, out, strlen(out), 0);
}

void handle_command(int fd, char *line) {
    char *sep = strchr(line, '|');
    if (!sep) {
        send_text(fd, "ERROR: Use COMMAND|username.");
        return;
    }
    *sep = '\0';
    char *action = line;
    char *username = sep + 1;
    username[strcspn(username, "\r\n")] = '\0';

    if (strlen(username) == 0 || strlen(username) > 100 ||
        strchr(username, '\'') || strchr(username, '\\')) {
        send_text(fd, "ERROR: Invalid username.");
        return;
    }

    char query[1200], response[BUFFER_SIZE];
    MYSQL *conn = db_connect();
    if (!conn) {
        send_text(fd, "ERROR: Cannot connect to database.");
        return;
    }

    if (strcmp(action, "START") == 0) {
        snprintf(query, sizeof(query),
            "SELECT session_id FROM charging_records WHERE `user`='%s' "
            "AND status='ACTIVE' LIMIT 1", username);
        if (mysql_query(conn, query) != 0) {
            send_text(fd, "ERROR: Database query failed.");
        } else {
            MYSQL_RES *res = mysql_store_result(conn);
            if (res && mysql_num_rows(res) > 0) {
                send_text(fd, "ERROR: User already has an active session.");
                mysql_free_result(res);
                mysql_close(conn);
                return;
            } else {
                if (res) mysql_free_result(res);
                snprintf(query, sizeof(query),
                    "INSERT INTO charging_records (`user`,points,status,started_at,datetime_stamp) "
                    "VALUES ('%s',0,'ACTIVE',NOW(),NOW())", username);
                if (mysql_query(conn, query) == 0)
                    send_text(fd, "OK: Charging started. Rate: RM0.70/30 seconds.");
                else send_text(fd, "ERROR: Could not start charging.");
                mysql_close(conn);
                return;
            }
        }
    } else if (strcmp(action, "STOP") == 0) {
        snprintf(query, sizeof(query),
            "UPDATE charging_records SET status='COMPLETED',ended_at=NOW(),"
            "duration_seconds=TIMESTAMPDIFF(SECOND,started_at,NOW()),"
            "amount_rm=FLOOR(TIMESTAMPDIFF(SECOND,started_at,NOW())/30)*0.70,"
            "points=FLOOR(TIMESTAMPDIFF(SECOND,started_at,NOW())/30)*0.2,"
            "datetime_stamp=NOW() WHERE `user`='%s' AND status='ACTIVE'", username);

        if (mysql_query(conn, query) == 0 && mysql_affected_rows(conn) > 0) {
            snprintf(query, sizeof(query),
                "SELECT duration_seconds,amount_rm,points FROM charging_records "
                "WHERE `user`='%s' ORDER BY session_id DESC LIMIT 1", username);
            if (mysql_query(conn, query) == 0) {
                MYSQL_RES *res = mysql_store_result(conn);
                MYSQL_ROW row = mysql_fetch_row(res);
                if (row) {
                    snprintf(response, sizeof(response),
                        "OK: Stopped | Duration: %ss | Payment: RM%s | Points: %s",
                        row[0], row[1], row[2]);
                    send_text(fd, response);
                } else send_text(fd, "ERROR: Could not read final session.");
                mysql_free_result(res);
            } else send_text(fd, "ERROR: Could not retrieve final session.");
        } else send_text(fd, "ERROR: No active session found.");
    } else if (strcmp(action, "STATUS") == 0) {
        snprintf(query, sizeof(query),
            "SELECT duration_seconds,amount_rm,points FROM charging_records "
            "WHERE `user`='%s' AND status='ACTIVE' ORDER BY session_id DESC LIMIT 1", username);
        if (mysql_query(conn, query) == 0) {
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row = mysql_fetch_row(res);
            if (row) {
                snprintf(response, sizeof(response),
                    "OK: ACTIVE | Duration: %ss | Current charge: RM%s | Session points: %s",
                    row[0], row[1], row[2]);
                send_text(fd, response);
            } else send_text(fd, "OK: No active charging session.");
            mysql_free_result(res);
        } else send_text(fd, "ERROR: Database query failed.");
    } else if (strcmp(action, "POINTS") == 0) {
        snprintf(query, sizeof(query),
            "SELECT COALESCE(SUM(points),0) FROM charging_records WHERE `user`='%s'", username);
        if (mysql_query(conn, query) == 0) {
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row = mysql_fetch_row(res);
            snprintf(response, sizeof(response), "OK: Total points: %s", row ? row[0] : "0");
            send_text(fd, response);
            mysql_free_result(res);
        } else send_text(fd, "ERROR: Database query failed.");
    } else {
        send_text(fd, "ERROR: Use START, STATUS, STOP or POINTS.");
    }
    mysql_close(conn);
}

void *client_thread(void *arg) {
    int fd = *(int *)arg;
    free(arg);
    char buffer[BUFFER_SIZE];
    ssize_t n;
    while ((n = recv(fd, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[n] = '\0';
        char *line = strtok(buffer, "\n");
        while (line) {
            handle_command(fd, line);
            line = strtok(NULL, "\n");
        }
    }
    close(fd);
    return NULL;
}

int main(void) {
    signal(SIGPIPE, SIG_IGN);

    db_host = getenv("DB_HOST");
    if (!db_host) db_host = "mysql";

    db_user = getenv("DB_USER");
    if (!db_user) db_user = "root";

    db_password = getenv("DB_PASSWORD");
    if (!db_password) db_password = "root123";

    db_name = getenv("DB_NAME");
    if (!db_name) db_name = "ev_charging";

    pthread_t updater;
    pthread_create(&updater, NULL, points_updater, NULL);
    pthread_detach(updater);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }
    int yes = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in address = {0};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind"); return 1;
    }
    if (listen(server_fd, 10) < 0) { perror("listen"); return 1; }
    printf("C EV server listening on port %d\n", PORT);

    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) { perror("accept"); continue; }
        int *arg = malloc(sizeof(int));
        *arg = client_fd;
        pthread_t thread;
        pthread_create(&thread, NULL, client_thread, arg);
        pthread_detach(thread);
    }
    close(server_fd);
    return 0;
}