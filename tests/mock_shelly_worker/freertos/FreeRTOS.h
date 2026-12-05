#pragma once
constexpr int pdPASS=1;
struct portMUX_TYPE { bool held=false; };
#define portMUX_INITIALIZER_UNLOCKED {}
void portENTER_CRITICAL(portMUX_TYPE*);
void portEXIT_CRITICAL(portMUX_TYPE*);
constexpr unsigned pdMS_TO_TICKS(unsigned ms) { return ms; }
