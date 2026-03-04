#ifndef MSG_HELPER_H
#define MSG_HELPER_H

#include <stdbool.h>
#include <stddef.h>

// ===================== 크로스플랫폼 핸들 정의 =====================
#ifdef _WIN32
    #include <windows.h>
    typedef HANDLE msg_handle_t;
    #define MSG_INVALID_HANDLE INVALID_HANDLE_VALUE
#else   // Linux 빌드 시 -lrt 옵션 추가 필요
    #include <mqueue.h>
    typedef mqd_t msg_handle_t;
    #define MSG_INVALID_HANDLE (mqd_t)-1
#endif
// ==================================================================

// Recver (메시지 수신 설정)
msg_handle_t msg_queue_create(const char* name, size_t max_msg_size);

// Sender (메시지 송신 설정)
msg_handle_t msg_queue_open(const char* name);

bool msg_queue_send(msg_handle_t mq, const void* data, size_t size);

long msg_queue_recv(msg_handle_t mq, void* buffer, size_t max_size);    // blocking

void msg_queue_close(msg_handle_t mq);

void msg_queue_destroy(const char* name);

#endif // MSG_HELPER_H