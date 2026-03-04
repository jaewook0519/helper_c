#include "tcp_helper.h"
#include <stdio.h>
#include <string.h>

// =========================================================
// 초기화 및 정리 함수 (OS 종속적 처리)
// =========================================================

bool tcp_init(void) {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "WSAStartup failed.\n");
        return false;
    }
#endif
    return true;
}

void tcp_cleanup(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

void tcp_close(tcp_socket_t sock) {
    if (sock == TCP_INVALID_SOCKET) return;
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

// ==================== 데이터 송수신 관련 ==================
int tcp_send(tcp_socket_t sock, const void* data, size_t size) {
    return send(sock, (const char*)data, (int)size, 0);
}

int tcp_recv(tcp_socket_t sock, void* buffer, size_t max_size) {
    return recv(sock, (char*)buffer, (int)max_size, 0);
}
// ======================== Server API =======================

tcp_socket_t tcp_server_listen(int port) {
    tcp_socket_t server_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_sock == TCP_INVALID_SOCKET) return TCP_INVALID_SOCKET;

    // 포트 재사용 옵션 (서버 재시작 시 "Address already in use" 에러 방지)
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY; // 모든 IP에서 접속 허용
    server_addr.sin_port = htons(port);

    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        tcp_close(server_sock);
        return TCP_INVALID_SOCKET;
    }

    // SOMAXCONN: 운영체제가 허용하는 최대 대기 큐 크기
    if (listen(server_sock, SOMAXCONN) < 0) {
        tcp_close(server_sock);
        return TCP_INVALID_SOCKET;
    }

    return server_sock;
}

tcp_socket_t tcp_server_accept(tcp_socket_t server_sock) {
    struct sockaddr_in client_addr;

    // Windows와 Linux의 주소 길이 타입 차이 처리
#ifdef _WIN32
    int client_len = sizeof(client_addr);
#else
    socklen_t client_len = sizeof(client_addr);
#endif

    tcp_socket_t client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &client_len);
    return client_sock;
}

// ======================= Client API ======================

tcp_socket_t tcp_client_connect(const char* ip, int port) {
    tcp_socket_t client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (client_sock == TCP_INVALID_SOCKET) return TCP_INVALID_SOCKET;

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // IP 문자열을 네트워크 바이트 순서의 이진 데이터로 변환
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) <= 0) {
        tcp_close(client_sock);
        return TCP_INVALID_SOCKET;
    }

    if (connect(client_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        tcp_close(client_sock);
        return TCP_INVALID_SOCKET;
    }

    return client_sock;
}