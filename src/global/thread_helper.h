#ifndef THREAD_HELPER_H
#define THREAD_HELPER_H

#include <stdbool.h>
#include <stddef.h>

// ===================== 크로스플랫폼 핸들 정의 =====================
#ifdef _WIN32
    #include <windows.h>
    typedef HANDLE thread_handle_t;
    #define THREAD_INVALID_HANDLE NULL
#else   // 리눅스 빌드 시 -pthread 옵션 추가 필요
    #include <pthread.h>
    typedef pthread_t thread_handle_t;
    #define THREAD_INVALID_HANDLE (pthread_t)0
#endif
// ==================================================================

// 사용자가 작성할 스레드 함수의 형태 정의
typedef void (*thread_func_t)(void* arg);

// 성공 시 핸들 반환, 실패 시 THREAD_INVALID_HANDLE 반환
thread_handle_t thread_create(thread_func_t func, void* arg);

bool thread_join(thread_handle_t thread);

bool thread_detach(thread_handle_t thread);

void thread_sleep(int milliseconds);

#endif // THREAD_HELPER_H