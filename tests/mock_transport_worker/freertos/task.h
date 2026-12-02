#pragma once
#include "FreeRTOS.h"
using TaskHandle_t=void*;
int xTaskCreate(void (*fn)(void*),const char*,unsigned,void*,unsigned,TaskHandle_t*);
void xTaskNotifyGive(TaskHandle_t);
unsigned ulTaskNotifyTake(int,unsigned);
