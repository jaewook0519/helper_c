#include "msg_helper.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
// ===================== Windows (Mailslot) =====================

msg_handle_t msg_queue_create(const char* name, size_t max_msg_size) {
    char slot_name[256];
    snprintf(slot_name, sizeof(slot_name), "\\\\.\\mailslot\\%s", name);

    HANDLE hSlot = CreateMailslotA(slot_name, 0, MAILSLOT_WAIT_FOREVER, NULL);  // blocking

    if (hSlot == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "CreateMailslot failed (%lu)\n", GetLastError());
    }
    return hSlot;
}

msg_handle_t msg_queue_open(const char* name) {
    char slot_name[256];
    snprintf(slot_name, sizeof(slot_name), "\\\\.\\mailslot\\%s", name);

    HANDLE hFile = CreateFileA(slot_name,
        GENERIC_WRITE,
        FILE_SHARE_READ, // 다른 프로세스도 읽을 수 있도록 허용
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    return hFile;
}

bool msg_queue_send(msg_handle_t mq, const void* data, size_t size) {
    if (mq == MSG_INVALID_HANDLE) return false;

    DWORD bytes_written;
    BOOL result = WriteFile(mq, data, (DWORD)size, &bytes_written, NULL);
    return (result && bytes_written == size);
}

long msg_queue_recv(msg_handle_t mq, void* buffer, size_t max_size) {
    if (mq == MSG_INVALID_HANDLE) return -1;

    DWORD bytes_read;
    BOOL result = ReadFile(mq, buffer, (DWORD)max_size, &bytes_read, NULL);

    if (result && bytes_read > 0) {
        return (long)bytes_read;
    }
    return -1;
}

void msg_queue_close(msg_handle_t mq) {
    if (mq != MSG_INVALID_HANDLE) {
        CloseHandle(mq);
    }
}

void msg_queue_destroy(const char* name) {
    (void)name;
}

#else
// ===================== Linux 구현 (POSIX MQ) =====================
#include <fcntl.h>
#include <sys/stat.h>

msg_handle_t msg_queue_create(const char* name, size_t max_msg_size) {
    char mq_name[256];
    snprintf(mq_name, sizeof(mq_name), "/%s", name);

    struct mq_attr attr;
    attr.mq_flags = 0;
    attr.mq_maxmsg = 10; // max_queue_size
    attr.mq_msgsize = max_msg_size;
    attr.mq_curmsgs = 0;

    mqd_t mq = mq_open(mq_name, O_CREAT | O_RDONLY, 0666, &attr);
    if (mq == (mqd_t)-1) {
        perror("mq_open (create) failed");
    }
    return mq;
}

msg_handle_t msg_queue_open(const char* name) {
    char mq_name[256];
    snprintf(mq_name, sizeof(mq_name), "/%s", name);

    mqd_t mq = mq_open(mq_name, O_WRONLY);
    return mq;
}

bool msg_queue_send(msg_handle_t mq, const void* data, size_t size) {
    if (mq == MSG_INVALID_HANDLE) return false;

    return (mq_send(mq, (const char*)data, size, 0) == 0);
}

long msg_queue_recv(msg_handle_t mq, void* buffer, size_t max_size) {
    if (mq == MSG_INVALID_HANDLE) return -1;

    ssize_t bytes_read = mq_receive(mq, (char*)buffer, max_size, NULL); // blocking
    return (long)bytes_read;
}

void msg_queue_close(msg_handle_t mq) {
    if (mq != MSG_INVALID_HANDLE) {
        mq_close(mq);
    }
}

void msg_queue_destroy(const char* name) {
    char mq_name[256];
    snprintf(mq_name, sizeof(mq_name), "/%s", name);
    mq_unlink(mq_name);
}
#endif