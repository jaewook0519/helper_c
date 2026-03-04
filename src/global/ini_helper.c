#include "ini_helper.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


static char* trim_whitespace(char* str) {
    char* end;
    while(isspace((unsigned char)*str)) str++;
    if(*str == 0) return str;
    end = str + strlen(str) - 1;
    while(end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return str;
}

void ini_read_string(const char* filename, const char* section, const char* key, const char* default_val, char* out_buf, size_t buf_size) {
    if (default_val) strncpy(out_buf, default_val, buf_size);
    else out_buf[0] = '\0';

    FILE* fp = fopen(filename, "r");
    if (!fp) return;

    char line[512];
    char current_section[128] = {0};

    while (fgets(line, sizeof(line), fp)) {
        char* trimmed = trim_whitespace(line);
        if (trimmed[0] == ';' || trimmed[0] == '#') continue;   // 주석 라인 스킵

        if (trimmed[0] == '[' && strchr(trimmed, ']')) {
            char* end = strchr(trimmed, ']');
            *end = '\0';
            strncpy(current_section, trimmed + 1, sizeof(current_section));
            continue;
        }

        if (strcmp(current_section, section) == 0) {
            char* delim = strchr(trimmed, '=');
            if (delim) {
                *delim = '\0'; // '=' 위치를 NULL로 바꿔서 Key와 Value 분리
                char* k = trim_whitespace(trimmed);
                if (strcmp(k, key) == 0) {
                    char* v = trim_whitespace(delim + 1);
                    strncpy(out_buf, v, buf_size);
                    break;
                }
            }
        }
    }
    fclose(fp);
}

int ini_read_int(const char* filename, const char* section, const char* key, int default_val) {
    char buf[64];
    char def_buf[64];
    snprintf(def_buf, sizeof(def_buf), "%d", default_val);
    ini_read_string(filename, section, key, def_buf, buf, sizeof(buf));
    return atoi(buf);
}