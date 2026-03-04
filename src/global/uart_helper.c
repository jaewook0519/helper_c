#include "uart_helper.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
// ===================== Windows 구현 =====================

uart_handle_t uart_open(const char* port_name, int baudrate) {
    char full_port_name[64];
    // COM10 이상의 포트는 "\\.\COMx" 형식으로 자동 변환
    snprintf(full_port_name, sizeof(full_port_name), "\\\\.\\%s", port_name);

    uart_handle_t hSerial = CreateFileA(full_port_name,
        GENERIC_READ | GENERIC_WRITE,
        0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);

    if (hSerial == UART_INVALID_HANDLE) return UART_INVALID_HANDLE;

    // 통신 파라미터 설정 (DCB)
    DCB dcbSerialParams = { 0 };
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);

    if (!GetCommState(hSerial, &dcbSerialParams)) {
        CloseHandle(hSerial);
        return UART_INVALID_HANDLE;
    }

    dcbSerialParams.BaudRate = baudrate;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;

    if (!SetCommState(hSerial, &dcbSerialParams)) {
        CloseHandle(hSerial);
        return UART_INVALID_HANDLE;
    }

    // Set Timeout
    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    SetCommTimeouts(hSerial, &timeouts);

    return hSerial;
}

int uart_write(uart_handle_t handle, const void* data, size_t size) {
    if (handle == UART_INVALID_HANDLE) return -1;
    DWORD bytes_written;
    if (WriteFile(handle, data, (DWORD)size, &bytes_written, NULL)) {
        return (int)bytes_written;
    }
    return -1;
}

int uart_read(uart_handle_t handle, void* buffer, size_t max_size) {
    if (handle == UART_INVALID_HANDLE) return -1;
    DWORD bytes_read;
    if (ReadFile(handle, buffer, (DWORD)max_size, &bytes_read, NULL)) {
        return (int)bytes_read;
    }
    return -1;
}

void uart_close(uart_handle_t handle) {
    if (handle != UART_INVALID_HANDLE) {
        CloseHandle(handle);
    }
}

#else
// ===================== Linux 구현 =====================
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <errno.h>

// 정수형 보드레이트를 POSIX termios 상수로 변환하는 내부 도우미 함수
static speed_t get_baudrate(int baudrate) {
    switch (baudrate) {
        case 9600: return B9600;
        case 19200: return B19200;
        case 38400: return B38400;
        case 57600: return B57600;
        case 115200: return B115200;
        // 필요시 더 추가 가능
        default: return B9600;
    }
}

uart_handle_t uart_open(const char* port_name, int baudrate) {
    // O_RDWR: 읽기/쓰기 모드, O_NOCTTY: 터미널 제어 안 함, O_NDELAY: Non-blocking
    int fd = open(port_name, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1) return UART_INVALID_HANDLE;

    // 포트를 blocking 모드로 변경 (VMIN/VTIME으로 타임아웃 제어)
    fcntl(fd, F_SETFL, 0);

    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        close(fd);
        return UART_INVALID_HANDLE;
    }

    speed_t speed = get_baudrate(baudrate);
    cfsetospeed(&tty, speed);
    cfsetispeed(&tty, speed);

    // 8-N-1 설정
    tty.c_cflag &= ~PARENB;        // 패리티 비트 해제
    tty.c_cflag &= ~CSTOPB;        // 1 Stop bit
    tty.c_cflag &= ~CSIZE;         // 마스크 클리어
    tty.c_cflag |= CS8;            // 8 Data bits
    tty.c_cflag |= CREAD | CLOCAL; // 수신 활성화 및 로컬 라인 설정

    // 기타 통신 방해 요소(에코, 캐리지 리턴 등) 비활성화 (Raw 모드)
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY); // SW 흐름제어 비활성화
    tty.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL);
    tty.c_oflag &= ~OPOST; // 원시 출력 모드

    // 타임아웃 설정 (0.5초 동안 대기, 데이터가 없으면 0 리턴)
    tty.c_cc[VMIN] = 0;  // 0바이트라도 리턴
    tty.c_cc[VTIME] = 5; // 0.5초 (5 deciseconds)

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        close(fd);
        return UART_INVALID_HANDLE;
    }

    return fd;
}

int uart_write(uart_handle_t handle, const void* data, size_t size) {
    if (handle == UART_INVALID_HANDLE) return -1;
    return write(handle, data, size);
}

int uart_read(uart_handle_t handle, void* buffer, size_t max_size) {
    if (handle == UART_INVALID_HANDLE) return -1;
    return read(handle, buffer, max_size);
}

void uart_close(uart_handle_t handle) {
    if (handle != UART_INVALID_HANDLE) {
        close(handle);
    }
}
#endif