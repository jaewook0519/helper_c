#include "thread_helper.h"
#include <stdlib.h>

#ifdef _WIN32
// ===================== Windows 구현 =====================

// Windows CreateThread 규격에 맞추기 위한 내부 데이터 구조
typedef struct {
    thread_func_t user_func;
    void* user_arg;
} win_thread_args_t;

// Windows 전용 중간 다리(Proxy) 함수
static DWORD WINAPI win_thread_proxy(LPVOID lpParam) {
    win_thread_args_t* args = (win_thread_args_t*)lpParam;
    thread_func_t func = args->user_func;
    void* arg = args->user_arg;

    // 메모리 해제 후 사용자 함수 실행
    free(args);
    func(arg);

    return 0;
}

thread_handle_t thread_create(thread_func_t func, void* arg) {
    if (!func) return THREAD_INVALID_HANDLE;

    // Proxy에 전달할 인자 할당
    win_thread_args_t* args = (win_thread_args_t*)malloc(sizeof(win_thread_args_t));
    if (!args) return THREAD_INVALID_HANDLE;

    args->user_func = func;
    args->user_arg = arg;

    HANDLE hThread = CreateThread(NULL, 0, win_thread_proxy, args, 0, NULL);

    if (hThread == NULL) {
        free(args);
        return THREAD_INVALID_HANDLE;
    }

    return hThread;
}

bool thread_join(thread_handle_t thread) {
    if (thread == THREAD_INVALID_HANDLE) return false;
    if (WaitForSingleObject(thread, INFINITE) == WAIT_OBJECT_0) {
        CloseHandle(thread);
        return true;
    }
    return false;
}

bool thread_detach(thread_handle_t thread) {
    if (thread == THREAD_INVALID_HANDLE) return false;
    // Windows에서는 핸들을 닫아버리면 백그라운드에서 알아서 실행되다 종료 시 자원이 반환됩니다.
    CloseHandle(thread);
    return true;
}

void thread_sleep(int milliseconds) {
    Sleep((DWORD)milliseconds);
}

#else
// ===================== Linux 구현 =====================
#include <unistd.h>

// POSIX pthread 규격에 맞추기 위한 내부 데이터 구조
typedef struct {
    thread_func_t user_func;
    void* user_arg;
} posix_thread_args_t;

// Linux 전용 중간 다리(Proxy) 함수
static void* posix_thread_proxy(void* arg) {
    posix_thread_args_t* args = (posix_thread_args_t*)arg;
    thread_func_t func = args->user_func;
    void* user_arg = args->user_arg;

    free(args);
    func(user_arg);

    return NULL;
}

thread_handle_t thread_create(thread_func_t func, void* arg) {
    if (!func) return THREAD_INVALID_HANDLE;

    posix_thread_args_t* args = (posix_thread_args_t*)malloc(sizeof(posix_thread_args_t));
    if (!args) return THREAD_INVALID_HANDLE;

    args->user_func = func;
    args->user_arg = arg;

    pthread_t thread;
    if (pthread_create(&thread, NULL, posix_thread_proxy, args) != 0) {
        free(args);
        return THREAD_INVALID_HANDLE;
    }

    return thread;
}

bool thread_join(thread_handle_t thread) {
    if (thread == THREAD_INVALID_HANDLE) return false;
    return (pthread_join(thread, NULL) == 0);
}

bool thread_detach(thread_handle_t thread) {
    if (thread == THREAD_INVALID_HANDLE) return false;
    return (pthread_detach(thread) == 0);
}

void thread_sleep(int milliseconds) {
    usleep(milliseconds * 1000);
}
#endif