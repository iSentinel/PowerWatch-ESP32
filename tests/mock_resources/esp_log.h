#pragma once
void record_stack_log(bool unavailable,const char* tag,const char* format,...);
#define ESP_LOGI(tag,...) record_stack_log(false,tag,__VA_ARGS__)
#define ESP_LOGW(tag,...) record_stack_log(true,tag,__VA_ARGS__)
