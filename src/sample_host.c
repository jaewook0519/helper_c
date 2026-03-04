#include <stdio.h>
#include <string.h>
#include "logger.h"
#include "shm_helper.h"
#include "tcp_helper.h"
#include "msg_helper.h"
#include "thread_helper.h"

// TCP 수신 및 메시지 전달 스레드
void host_recv_thread(void* arg) {
    tcp_socket_t client_sock = (tcp_socket_t)(size_t)arg;

    // Client에게 데이터를 전달할 큐 열기 (송신자)
    msg_handle_t client_q = msg_queue_open("HOST_TO_CLIENT_Q");

    char buffer[1024];
    while (1) {
        int len = tcp_recv(client_sock, buffer, sizeof(buffer) - 1);
        if (len <= 0) {
            LOG_WARN("[Host] TCP 연결 끊어짐");
            break;
        }
        buffer[len] = '\0';
        LOG_INFO("[Host] TCP 수신(Raw): %s", buffer);

        // 받은 데이터를 그대로 공유 메시지로 Client에게 전송
        if (client_q != MSG_INVALID_HANDLE) {
            msg_queue_send(client_q, buffer, len);
        }
    }

    msg_queue_close(client_q);
    tcp_close(client_sock);
}

int main() {
    logger_init(NULL, LOG_LEVEL_DEBUG);
    if (!tcp_init()) return -1;

    SHM_SYSTEM_SET* system_data = shm_open("SHM_SYSTEM_SET", sizeof(SHM_SYSTEM_SET));
    SHM_PROC_DATA* proc_data = shm_open("SHM_PROC_DATA", sizeof(SHM_PROC_DATA));

    proc_data->pid[HOST_PID] = get_current_pid();
    // TODO. 프로세스 상태 업데이트 등등

    LOG_INFO("[Host] TCP 서버 시작 준비 중...");
    tcp_socket_t server_sock = tcp_server_listen(system_data->tcp_port);

    if (server_sock == TCP_INVALID_SOCKET) {
        LOG_ERROR("[Host] 포트 바인딩 실패");
        return -1;
    }

    LOG_INFO("[Host] 연결 대기 중...");
    while (1) {
        tcp_socket_t client_sock = tcp_server_accept(server_sock);
        if (client_sock != TCP_INVALID_SOCKET) {
            LOG_INFO("[Host] 새로운 클라이언트 접속!");
            thread_handle_t th = thread_create(host_recv_thread, (void*)(size_t)client_sock);
            thread_detach(th);
        }
    }

    tcp_cleanup();
    return 0;
}