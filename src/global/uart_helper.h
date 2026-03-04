#ifndef UART_HELPER_H
#define UART_HELPER_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// ===================== 크로스플랫폼 핸들 정의 =====================
#ifdef _WIN32
    #include <windows.h>
    typedef HANDLE uart_handle_t;
    #define UART_INVALID_HANDLE INVALID_HANDLE_VALUE
#else
    typedef int uart_handle_t;
    #define UART_INVALID_HANDLE -1
#endif
// ==================================================================

// 성공 시 핸들 반환, 실패 시 UART_INVALID_HANDLE 반환
uart_handle_t uart_open(const char* port_name, int baudrate);

// 성공 시 보낸 바이트 수 반환, 실패 시 -1
int uart_write(uart_handle_t handle, const void* data, size_t size);

// 성공 시 읽은 바이트 수 반환, 수신 데이터가 없으면 0, 실패 시 -1
int uart_read(uart_handle_t handle, void* buffer, size_t max_size);

void uart_close(uart_handle_t handle);

#endif // UART_HELPER_H