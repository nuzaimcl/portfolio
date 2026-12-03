#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 8080
#define BUF_SIZE 8192

int get_content_length(const char *headers) {
    const char *p = strstr(headers, "Content-Length:");
    if (!p) p = strstr(headers, "content-length:");
    if (!p) return 0;
    p += 15;
    while (*p == ' ' || *p == '\t') p++;
    return atoi(p);
}

void send_response(SOCKET client, const char *status, const char *body) {
    char response[1024];
    int len = snprintf(
        response, sizeof(response),
        "HTTP/1.1 %s\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status, (int)strlen(body), body
    );
    send(client, response, len, 0);
}

int main(void) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed.\n");
        return 1;
    }

    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd == INVALID_SOCKET) {
        printf("Socket creation failed.\n");
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        printf("Bind failed on port %d. Is another server.exe running?\n", PORT);
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    if (listen(server_fd, 10) == SOCKET_ERROR) {
        printf("Listen failed.\n");
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    printf("C Server listening on http://127.0.0.1:%d ...\n", PORT);
    fflush(stdout);

    while (1) {
        SOCKET client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == INVALID_SOCKET) continue;

        char buf[BUF_SIZE];
        int total = 0;
        char *hdr_end = NULL;

        // 1. Read HTTP headers
        while (total < BUF_SIZE - 1) {
            int n = recv(client_fd, buf + total, BUF_SIZE - 1 - total, 0);
            if (n <= 0) break;
            total += n;
            buf[total] = '\0';
            hdr_end = strstr(buf, "\r\n\r\n");
            if (hdr_end) break;
        }

        if (total <= 0 || !hdr_end) {
            closesocket(client_fd);
            continue;
        }

        // 2. Handle CORS preflight OPTIONS request
        if (strncmp(buf, "OPTIONS ", 8) == 0) {
            send_response(client_fd, "200 OK", "");
            closesocket(client_fd);
            continue;
        }

        // 3. Handle POST request and ensure full body is received
        if (strncmp(buf, "POST ", 5) == 0) {
            *hdr_end = '\0';
            int content_len = get_content_length(buf);
            char *body = hdr_end + 4;
            int body_received = total - (int)(body - buf);

            while (body_received < content_len && total < BUF_SIZE - 1) {
                int n = recv(client_fd, buf + total, BUF_SIZE - 1 - total, 0);
                if (n <= 0) break;
                total += n;
                buf[total] = '\0';
                body_received = total - (int)(body - buf);
            }

            if (content_len > 0 && body_received > content_len) {
                body[content_len] = '\0';
            }

            printf("\n--- New Form Submission ---\n%s\n", body);
            fflush(stdout);

            FILE *fp = fopen("C:\\Users\\CEC\\Desktop\\nuzaim\\messages.txt", "a");
            if (fp) {
                fprintf(fp, "--- New Message ---\n%s\n\n", body);
                fflush(fp);
                fclose(fp);
            } else {
                printf("Error: Could not open messages.txt\n");
                fflush(stdout);
            }

            send_response(client_fd, "200 OK", "Saved");
        } else {
            send_response(client_fd, "405 Method Not Allowed", "POST only");
        }

        closesocket(client_fd);
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}