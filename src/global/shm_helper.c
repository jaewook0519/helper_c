#include "shm_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    void* shm_create(const char* name, size_t size) {
        char full_name[256];
        snprintf(full_name, sizeof(full_name), "%s%s", SHM_NAME_PREFIX, name);

        HANDLE hMap = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)size, full_name);

        if (hMap == NULL) {
            fprintf(stderr, "CreateFileMapping failed (%lu)\n", GetLastError());
            return NULL;
        }

        void* ptr = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, size);
        if (ptr == NULL) {
            CloseHandle(hMap);
            return NULL;
        }

        // 0으로 초기화
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            memset(ptr, 0, size);
        }

        return ptr;
    }

    void* shm_open(const char* name, size_t size) {
        char full_name[256];
        snprintf(full_name, sizeof(full_name), "%s%s", SHM_NAME_PREFIX, name);

        HANDLE hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, full_name);
        if (hMap == NULL) return NULL;

        void* ptr = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, size);
        CloseHandle(hMap);
        return ptr;
    }

    void shm_close(void* ptr, size_t size) {
        if (ptr) UnmapViewOfFile(ptr);
    }

    void shm_delete(const char* name) {
        return;
    }

    void shm_ringbuf_lock(volatile int* mtx) {
        while (InterlockedCompareExchange((LONG volatile*)mtx, 1, 0) != 0) {
            YieldProcessor();   // CPU 점유율 줄이기
        }
    }

    void shm_ringbuf_unlock(volatile int* mtx) {
        InterlockedExchange((LONG volatile*)mtx, 0);
    }

#else   // Linux/Unix
    void* shm_create(const char* name, size_t size) {
        char full_name[256];
        snprintf(full_name, sizeof(full_name), "%s%s", SHM_NAME_PREFIX, name);

        // O_CREAT: 생성, O_EXCL: 이미 존재하면 실패 (초기화 보장)
        int fd = shm_open(full_name, O_CREAT | O_RDWR, 0666);
        if (fd == -1) {
            perror("shm_create: shm_open failed");
            return NULL;
        }

        if (ftruncate(fd, size) == -1) {
            perror("shm_create: ftruncate failed");
            close(fd);
            return NULL;
        }

        void* ptr = mmap(0, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);

        if (ptr == MAP_FAILED) return NULL;

        // 초기화
        memset(ptr, 0, size);
        return ptr;
    }

    void* shm_open(const char* name, size_t size) {
        char full_name[256];
        snprintf(full_name, sizeof(full_name), "%s%s", SHM_NAME_PREFIX, name);

        int fd = shm_open(full_name, O_RDWR, 0666);
        if (fd == -1) return NULL;

        void* ptr = mmap(0, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);

        return (ptr == MAP_FAILED) ? NULL : ptr;
    }

    void shm_close(void* ptr, size_t size) {
        if (ptr) munmap(ptr, size);
    }

    void shm_delete(const char* name) {
        char full_name[256];
        snprintf(full_name, sizeof(full_name), "%s%s", SHM_NAME_PREFIX, name);
        shm_unlink(full_name);
    }

    void shm_ringbuf_lock(volatile int* mtx) {
        while (__sync_val_compare_and_swap(mtx, 0, 1) != 0) {
            sched_yield();  // CPU 점유율 줄이기
        }
    }

    void shm_ringbuf_unlock(volatile int* mtx) {
        __sync_lock_release(mtx);
    }

#endif