#ifndef LOGGER_H
#define LOGGER_H

#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_FATAL
} log_level_t;

// log_dir_path가 NULL이면 콘솔에 출력
bool logger_init(const char* log_dir_path, log_level_t min_level);

void logger_cleanup(void);

void logger_set_level(log_level_t level);

void logger_log(log_level_t level, const char* file, int line, const char* format, ...);

// 디렉토리 용량 확인, max_bytes를 초과하면 가장 오래된 파일부터 삭제
void logger_manage_directory_size(const char* dir_path, size_t max_bytes);

// ==================== 로그 매크로 ==================
#define LOG_DEBUG(...) logger_log(LOG_LEVEL_DEBUG, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_INFO(...)  logger_log(LOG_LEVEL_INFO,  __FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARN(...)  logger_log(LOG_LEVEL_WARN,  __FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(...) logger_log(LOG_LEVEL_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_FATAL(...) logger_log(LOG_LEVEL_FATAL, __FILE__, __LINE__, __VA_ARGS__)

#endif // LOGGER_H