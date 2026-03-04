#ifndef INI_HELPER_H
#define INI_HELPER_H

#include <stdbool.h>
#include <stddef.h>

// ini 파일에서 값 읽기 (에러 시 default_val 반환)
void ini_read_string(const char* filename, const char* section, const char* key, const char* default_val, char* out_buf, size_t buf_size);
int ini_read_int(const char* filename, const char* section, const char* key, int default_val);

#endif // INI_HELPER_H