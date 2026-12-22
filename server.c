#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <process.h> // _beginthreadex icin gerekli

#pragma comment(lib, "ws2_32.lib")

const char* get_mime_type(const char* path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "text/plain";
    if (strcmp(ext, ".html") == 0) return "text/html; charset=UTF-8";
    if (strcmp(ext, ".css") == 0)  return "text/css";
    if (strcmp(ext, ".js") == 0)   return "application/javascript";
    if (strcmp(ext, ".png") == 0)  return "image/png";
    if (strcmp(ext, ".jpg") == 0)  return "image/jpeg";
    return "text/plain";
}

void send_response(SOCKET client_socket, const char* status, const char* content_type, const char* body) {
    char header[512];
    snprintf(header, sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "\r\n", status, content_type, strlen(body));
    send(client_socket, header, strlen(header), 0);
    send(client_socket, body, strlen(body), 0);
}

void send_file(SOCKET client_socket, const char* file_path) {
    FILE *file = fopen(file_path, "rb");
    if (!file) {
        send_response(client_socket, "404 Not Found", "text/html; charset=UTF-8", "<h1>404 - Sayfa Bulunamadi!</h1>");
        return;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);

    char *file_buffer = (char*)malloc(file_size);
    fread(file_buffer, 1, file_size, file);
    fclose(file);

    char header[512];
    const char *mime = get_mime_type(file_path);
    snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n"
        "\r\n", mime, file_size);

    send(client_socket, header, strlen(header), 0);
    send(client_socket, file_buffer, file_size, 0);
    free(file_buffer);
}

// Her istemci baglantisi icin ayri calisacak Thread fonksiyonu
unsigned __stdcall handle_client(void* data) {
    SOCKET client_socket = *(SOCKET*)data;
    free(data); // Dinamik ayrilan soket isaretcisini temizle

    char buffer[2048] = {0};
    int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

    if (bytes_received > 0) {
        char method[16], path[256];
        if (sscanf(buffer, "%15s %255s", method, path) == 2) {
            printf("[Thread %lu] Istek: %s %s\n", GetCurrentThreadId(), method, path);

            // Guvenlik: Ust dizinlere erisimi (Path Traversal) engelle
            if (strstr(path, "..") != NULL) {
                send_response(client_socket, "403 Forbidden", "text/html; charset=UTF-8", "<h1>403 - Erisim Reddedildi!</h1>");
            } else {
                if (strcmp(path, "/") == 0) {
                    strcpy(path, "/index.html");
                }
                char full_path[512];
                snprintf(full_path, sizeof(full_path), "public%s", path);
                send_file(client_socket, full_path);
            }
        }
    }

    closesocket(client_socket);
    return 0;
}

int main() {
    WSADATA wsa;
    SOCKET server_fd;
    struct sockaddr_in server, client;
    int c = sizeof(struct sockaddr_in);

    WSAStartup(MAKEWORD(2, 2), &wsa);
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8080);

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));
    listen(server_fd, 10);

    printf("Multi-Threaded C HTTP Sunucusu hazir: http://localhost:8080\n");

    while (1) {
        SOCKET client_socket = accept(server_fd, (struct sockaddr *)&client, &c);
        if (client_socket != INVALID_SOCKET) {
            // Thread icinde yaris durumu (race condition) olmamasi icin soketi dinamik kopyala
            SOCKET* pclient = malloc(sizeof(SOCKET));
            *pclient = client_socket;
            
            HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, handle_client, pclient, 0, NULL);
            if (thread) {
                CloseHandle(thread); // Thread kaynaklarini is bitiminde otomatik serbest birak
            }
        }
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}
