#ifndef SHM_HELPER_H
#define SHM_HELPER_H

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

// ===================== 크로스플랫폼 정의 =====================
#ifdef _WIN32
    #include <windows.h>
    #define SHM_NAME_PREFIX "Local\\"
    #define get_current_pid() (int)GetCurrentProcessId()    // status update를 위해 임의 추가
#else
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <fcntl.h>
    #include <unistd.h>
    #define SHM_NAME_PREFIX "/"
    #define get_current_pid() (int)getpid()
#endif
// ============================================================
enum {  // PID
	HOST_PID,
    CLIENT_PID,
    WATCHDOG_PID,
    // 프로세스별로 추가하기
	TOTAL_PROCESS_NUMBER
};

enum {  // Ring Buffer ID. (First Byte Header = 0x80 | PROCESS_Q)
    HOST_Q,
    CLIENT_Q,
    WATCHDOG_Q,
    // 프로세스별로 추가하기
};

#define MAX_PROCESS TOTAL_PROCESS_NUMBER
#define BUF_SIZE   1024    // Ring Buffer Size
// ===================== 공유할 구조체 =====================
typedef struct {    // 프로세스 정보 구조체
	int     pid[MAX_PROCESS];
	int     prio[MAX_PROCESS];
	char	status[MAX_PROCESS];    // process status ('S' = start, 'D' = dead, 'R' = running)
	char    name[MAX_PROCESS][64];  // process name
} SHM_PROC_DATA;

typedef struct {    // Ring Buffer Struct
    volatile int head;              // dequeue
    volatile int tail;              // enqueue
    volatile int tail_mtx;          // 0: unlock, 1: lock
    uint8_t buffer[BUF_SIZE];
} shm_ringbuf_t;

typedef struct {    // INI Initial Data (Sample)
	char			host_ip[32];
	int				tcp_port;

	shm_ringbuf_t 	process_Q;
    // 프로세스 별 링버퍼 추가하기
} SHM_SYSTEM_SET;

// 데이터 별 구조체 추가 가능

// =========================================================


// ===================== 함수 원형 정의 ======================
void* shm_create(const char* name, size_t size);
void* shm_open(const char* name, size_t size);
void shm_close(void* ptr, size_t size);
void shm_delete(const char* name);

void shm_ringbuf_lock(volatile int* mtx);
void shm_ringbuf_unlock(volatile int* mtx);
// =========================================================

#endif // SHM_HELPER_H