#ifndef TCP_HELPER_H
#define TCP_HELPER_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

// ===================== 크로스플랫폼 소켓 타입 정의 =====================
#ifdef _WIN32   // Windows에서 빌드할 때 ws2_32 라이브러리 링크 필요
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET tcp_socket_t;
    #define TCP_INVALID_SOCKET INVALID_SOCKET
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    typedef int tcp_socket_t;
    #define TCP_INVALID_SOCKET -1
#endif
// ====================================================================
bool tcp_init(void);
int tcp_send(tcp_socket_t sock, const void* data, size_t size);
int tcp_recv(tcp_socket_t sock, void* buffer, size_t max_size);
void tcp_close(tcp_socket_t sock);
void tcp_cleanup(void);

// Server API
tcp_socket_t tcp_server_listen(int port);
tcp_socket_t tcp_server_accept(tcp_socket_t server_sock);   // blocking

// Client API
tcp_socket_t tcp_client_connect(const char* ip, int port);

#endif // TCP_HELPER_H