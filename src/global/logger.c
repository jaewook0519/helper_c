#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ===================== 잡다한 거 =====================
#ifdef _WIN32
    #include <windows.h>
    #include <direct.h>

    static CRITICAL_SECTION log_mutex;
    static void init_mutex() { InitializeCriticalSection(&log_mutex); }
    static void lock_mutex() { EnterCriticalSection(&log_mutex); }
    static void unlock_mutex() { LeaveCriticalSection(&log_mutex); }
    static void destroy_mutex() { DeleteCriticalSection(&log_mutex); }

    static void get_current_time(char* full_time, char* date_only) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        snprintf(date_only, 16, "%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
        snprintf(full_time, 64, "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    }

    static void make_dir(const char* dir) { _mkdir(dir); }

#else
    #include <pthread.h>
    #include <sys/time.h>
    #include <sys/stat.h>
    #include <dirent.h>
    #include <unistd.h>

    static pthread_mutex_t log_mutex;
    static void init_mutex() { pthread_mutex_init(&log_mutex, NULL); }
    static void lock_mutex() { pthread_mutex_lock(&log_mutex); }
    static void unlock_mutex() { pthread_mutex_unlock(&log_mutex); }
    static void destroy_mutex() { pthread_mutex_destroy(&log_mutex); }

    static void get_current_time(char* full_time, char* date_only) {
        struct timeval tv;
        gettimeofday(&tv, NULL);
        struct tm* tm_info = localtime(&tv.tv_sec);
        snprintf(date_only, 16, "%04d-%02d-%02d", tm_info->tm_year + 1900, tm_info->tm_mon + 1, tm_info->tm_mday);
        snprintf(full_time, 64, "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                tm_info->tm_year + 1900, tm_info->tm_mon + 1, tm_info->tm_mday,
                tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec, (int)(tv.tv_usec / 1000));
    }

    static void make_dir(const char* dir) { mkdir(dir, 0777); }
#endif
// ===================================================================

static FILE* log_file = NULL;
static char current_log_dir[256] = {0};
static char current_date_str[16] = {0};
static log_level_t current_min_level = LOG_LEVEL_DEBUG;
static bool is_initialized = false;

static const char* level_strings[] = { "DEBUG", "INFO", "WARN", "ERROR", "FATAL" };
static const char* level_colors[] = { "\x1b[36m", "\x1b[32m", "\x1b[33m", "\x1b[31m", "\x1b[35m" };
static const char* color_reset = "\x1b[0m";

bool logger_init(const char* log_dir_path, log_level_t min_level) {
    if (is_initialized) return true;
    init_mutex();
    current_min_level = min_level;

    if (log_dir_path != NULL) {
        strncpy(current_log_dir, log_dir_path, sizeof(current_log_dir) - 1);
        make_dir(current_log_dir);
    }

    is_initialized = true;
    return true;
}

void logger_cleanup(void) {
    if (!is_initialized) return;
    lock_mutex();
    if (log_file != NULL) {
        fclose(log_file);
        log_file = NULL;
    }
    unlock_mutex();
    destroy_mutex();
    is_initialized = false;
}

void logger_set_level(log_level_t level) {
    current_min_level = level;
}

void logger_log(log_level_t level, const char* file, int line, const char* format, ...) {
    if (!is_initialized || level < current_min_level) return;

    char time_buf[64];
    char date_buf[16];
    get_current_time(time_buf, date_buf);

    const char* file_name = strrchr(file, '/');
#ifdef _WIN32
    if (!file_name) file_name = strrchr(file, '\\');
#endif
    file_name = file_name ? file_name + 1 : file;

    lock_mutex();

    if (current_log_dir[0] != '\0') {
        if (strcmp(current_date_str, date_buf) != 0) {
            if (log_file) {
                fclose(log_file);
                log_file = NULL;
            }
            char filepath[512];
            snprintf(filepath, sizeof(filepath), "%s/%s.log", current_log_dir, date_buf);
            log_file = fopen(filepath, "a");
            if (log_file) {
                strncpy(current_date_str, date_buf, sizeof(current_date_str));
            }
        }
    }

    va_list args;

    if (log_file != NULL) { // 로그파일에 쓰기
        fprintf(log_file, "[%s] %-5s [%s:%d] ", time_buf, level_strings[level], file_name, line);
        va_start(args, format);
        vfprintf(log_file, format, args);
        va_end(args);
        fprintf(log_file, "\n");
        fflush(log_file);
    } else {    // 콘솔에 쓰기
        FILE* console_stream = (level >= LOG_LEVEL_ERROR) ? stderr : stdout;
        fprintf(console_stream, "%s[%s] %s %-5s %s[%s:%d] ",
                level_colors[level], time_buf, color_reset, level_strings[level], level_colors[level], file_name, line);

        va_start(args, format);
        vfprintf(console_stream, format, args);
        va_end(args);

        fprintf(console_stream, "%s\n", color_reset);
        fflush(console_stream);
    }

    unlock_mutex();
}


// =================== 디렉토리 용량 관리 ===================
typedef struct {
    char filepath[512];
    long long size;
    long long mtime;
} log_file_info_t;

static int compare_logs(const void* a, const void* b) {
    log_file_info_t* f1 = (log_file_info_t*)a;
    log_file_info_t* f2 = (log_file_info_t*)b;
    if (f1->mtime < f2->mtime) return -1;
    if (f1->mtime > f2->mtime) return 1;
    return 0;
}

void logger_manage_directory_size(const char* dir_path, size_t max_bytes) {
    if (!dir_path) return;

    int capacity = 64;
    int count = 0;
    long long total_size = 0;
    log_file_info_t* files = (log_file_info_t*)malloc(capacity * sizeof(log_file_info_t));
    if (!files) return;

#ifdef _WIN32
    WIN32_FIND_DATAA findFileData;
    char search_path[512];
    snprintf(search_path, sizeof(search_path), "%s\\*.log", dir_path);
    HANDLE hFind = FindFirstFileA(search_path, &findFileData);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                if (count >= capacity) {
                    capacity *= 2;
                    files = (log_file_info_t*)realloc(files, capacity * sizeof(log_file_info_t));
                }
                snprintf(files[count].filepath, sizeof(files[count].filepath), "%s\\%s", dir_path, findFileData.cFileName);
                files[count].size = ((long long)findFileData.nFileSizeHigh << 32) | findFileData.nFileSizeLow;

                ULARGE_INTEGER ull;
                ull.LowPart = findFileData.ftLastWriteTime.dwLowDateTime;
                ull.HighPart = findFileData.ftLastWriteTime.dwHighDateTime;
                files[count].mtime = ull.QuadPart;

                total_size += files[count].size;
                count++;
            }
        } while (FindNextFileA(hFind, &findFileData) != 0);
        FindClose(hFind);
    }
#else
    DIR* dir = opendir(dir_path);
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strstr(entry->d_name, ".log") != NULL) {
                if (count >= capacity) {
                    capacity *= 2;
                    files = (log_file_info_t*)realloc(files, capacity * sizeof(log_file_info_t));
                }
                snprintf(files[count].filepath, sizeof(files[count].filepath), "%s/%s", dir_path, entry->d_name);

                struct stat st;
                if (stat(files[count].filepath, &st) == 0) {
                    files[count].size = st.st_size;
                    files[count].mtime = (long long)st.st_mtime;
                    total_size += files[count].size;
                    count++;
                }
            }
        }
        closedir(dir);
    }
#endif

    if (total_size > (long long)max_bytes) {
        qsort(files, count, sizeof(log_file_info_t), compare_logs);

        for (int i = 0; i < count; i++) {
            if (total_size <= (long long)max_bytes) break;

            if (remove(files[i].filepath) == 0) {
                total_size -= files[i].size;
            }
        }
    }

    free(files);
}