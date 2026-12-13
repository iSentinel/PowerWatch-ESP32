#pragma once
void vTaskDelay(int ms);

struct tskTaskControlBlock;
using TaskHandle_t=tskTaskControlBlock*;
using UBaseType_t=unsigned int;
TaskHandle_t xTaskGetCurrentTaskHandle();
UBaseType_t uxTaskGetStackHighWaterMark(TaskHandle_t task);
