#include <stdio.h>
#include <string.h>
#include "logger.h"
#include "shm_helper.h"
#include "tcp_helper.h"
#include "msg_helper.h"
#include "thread_helper.h"

// 공유 메시지 수신 스레드
void msg_recv_thread(void* arg) {
    // 메시지 큐 생성 (수신자)
    msg_handle_t my_q = msg_queue_create("HOST_TO_CLIENT_Q", 1024);
    if (my_q == MSG_INVALID_HANDLE) {
        LOG_ERROR("[Client] 메시지 큐 생성 실패");
        return;
    }

    char buffer[1024];
    while (1) {
        // 메시지가 올 때까지 대기
        long len = msg_queue_recv(my_q, buffer, sizeof(buffer) - 1);
        if (len > 0) {
            buffer[len] = '\0';
            LOG_INFO("[Client] 메시지 큐 수신(From Host): %s", buffer);
        }
    }
    msg_queue_close(my_q);
}

int main() {
    logger_init(NULL, LOG_LEVEL_DEBUG);
    if (!tcp_init()) return -1;

    SHM_SYSTEM_SET* system_data = shm_open("SHM_SYSTEM_SET", sizeof(SHM_SYSTEM_SET));
    SHM_PROC_DATA* proc_data = shm_open("SHM_PROC_DATA", sizeof(SHM_PROC_DATA));

    proc_data->pid[CLIENT_PID] = get_current_pid();
    // TODO. 프로세스 상태 업데이트 등등

    // 1. 메시지 수신 스레드 시작
    thread_handle_t th = thread_create(msg_recv_thread, NULL);
    thread_detach(th);

    thread_sleep(500); // 큐가 만들어질 시간 확보

    // 2. TCP 서버 연결
    LOG_INFO("[Client] Host 서버 연결 시도...");
    tcp_socket_t sock = tcp_client_connect(system_data->host_ip, system_data->tcp_port);

    if (sock == TCP_INVALID_SOCKET) {
        LOG_ERROR("[Client] 서버 연결 실패");
        return -1;
    }
    LOG_INFO("[Client] 서버 연결 성공!");

    // 3. 주기적 KeepAlive 전송
    int count = 1;
    while (1) {
        char msg[128];
        snprintf(msg, sizeof(msg), "KeepAlive Pulse %d", count++);

        tcp_send(sock, msg, strlen(msg));
        LOG_DEBUG("[Client] TCP 송신: %s", msg);

        thread_sleep(2000); // 2초 주기
    }

    tcp_close(sock);
    tcp_cleanup();
    return 0;
}