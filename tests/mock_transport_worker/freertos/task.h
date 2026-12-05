#pragma once
#include "FreeRTOS.h"
using TaskHandle_t=void*;
int xTaskCreate(void (*fn)(void*),const char*,unsigned,void*,unsigned,TaskHandle_t*);
void xTaskNotifyGive(TaskHandle_t);
unsigned ulTaskNotifyTake(int,unsigned);

inline unsigned uxTaskGetStackHighWaterMark(TaskHandle_t task) {
    return task?0:1024;
}
