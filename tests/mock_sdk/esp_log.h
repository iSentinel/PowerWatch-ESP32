#pragma once
#include <cstdarg>
#include <cstdio>
inline void mock_esp_log(const char* tag,const char* format,...) {
    (void)tag;
    va_list args;
    va_start(args,format);
    char buffer[256];
    (void)std::vsnprintf(buffer,sizeof(buffer),format,args);
    va_end(args);
}
#define ESP_LOGI(tag,...) mock_esp_log(tag,__VA_ARGS__)
#define ESP_LOGW(tag,...) mock_esp_log(tag,__VA_ARGS__)
