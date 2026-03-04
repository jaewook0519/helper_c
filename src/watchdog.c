#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "logger.h"
#include "ini_helper.h"
#include "shm_helper.h"
#include "thread_helper.h"

// 크로스 플랫폼 프로세스 실행 및 생존 확인 함수
#ifdef _WIN32
    #include <windows.h>
    int launch_process(const char* cmd) {
        STARTUPINFOA si = { sizeof(si) };
        PROCESS_INFORMATION pi;
        if (CreateProcessA(NULL, (LPSTR)cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hThread);
            return pi.dwProcessId;
        }
        return 0;
    }
    bool is_process_alive(int pid) {
        HANDLE h = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (h == NULL) return false;
        DWORD res = WaitForSingleObject(h, 0);
        CloseHandle(h);
        return (res == WAIT_TIMEOUT); // 타임아웃이면 아직 실행 중
    }
#else
    #include <unistd.h>
    #include <signal.h>
    int launch_process(const char* cmd) {
        pid_t pid = fork();
        if (pid == 0) {
            execl(cmd, cmd, NULL);
            exit(1); // 실행 실패 시 종료
        }
        return pid;
    }
    bool is_process_alive(int pid) {
        return (kill(pid, 0) == 0); // 0 시그널을 보내 생존 확인
    }
#endif

int main() {
    logger_init(NULL, LOG_LEVEL_DEBUG);
    LOG_INFO("[Watchdog] 시스템 부팅 시작");

    char host_ip[32];
    ini_read_string("../config.ini", "SYSTEM", "host_ip", "127.0.0.1", host_ip, sizeof(host_ip));
    int tcp_port = ini_read_int("../config.ini", "SYSTEM", "tcp_port", 10000);

    SHM_SYSTEM_SET* system_data = shm_create("SHM_SYSTEM_SET", sizeof(SHM_SYSTEM_SET));
    SHM_PROC_DATA* proc_data = shm_create("SHM_PROC_DATA", sizeof(SHM_PROC_DATA));
    if (system_data == NULL || proc_data == NULL) {
        LOG_FATAL("[Watchdog] 공유 메모리 생성 실패");
        return -1;
    }

    LOG_INFO("[Watchdog] 설정 로드 완료 (IP: %s, Port: %d)", host_ip, tcp_port);
    strncpy(system_data->host_ip, host_ip, 32);
    system_data->tcp_port = tcp_port;

#ifdef _WIN32
    const char* cmd_host = "sample_host.exe";
    const char* cmd_client = "sample_client.exe";
#else
    const char* cmd_host = "./sample_host";
    const char* cmd_client = "./sample_client";
#endif

    while (1) {
        if (proc_data->pid[HOST_PID] == 0 || !is_process_alive(proc_data->pid[HOST_PID])) {
            LOG_WARN("[Watchdog] Host 프로세스가 죽어있습니다. 재시작합니다.");
            proc_data->pid[HOST_PID] = launch_process(cmd_host);
        }

        if (proc_data->pid[CLIENT_PID] == 0 || !is_process_alive(proc_data->pid[CLIENT_PID])) {
            LOG_WARN("[Watchdog] Client 프로세스가 죽어있습니다. 재시작합니다.");
            proc_data->pid[CLIENT_PID] = launch_process(cmd_client);
        }

        thread_sleep(3000); // 3초마다 생존 확인
    }

    return 0;
}