#pragma once
#include <cstdint>

// Minimal synthetic type surface; target CI compiles against the real SDK.
struct esp_mqtt_client;
using esp_mqtt_client_handle_t=esp_mqtt_client*;
using esp_event_base_t=const char*;
using esp_event_handler_t=void(*)(void*,esp_event_base_t,std::int32_t,void*);
enum esp_mqtt_event_id_t {
    MQTT_EVENT_ERROR, MQTT_EVENT_CONNECTED, MQTT_EVENT_DISCONNECTED,
    MQTT_EVENT_SUBSCRIBED, MQTT_EVENT_UNSUBSCRIBED, MQTT_EVENT_PUBLISHED,
    MQTT_EVENT_DATA, MQTT_EVENT_BEFORE_CONNECT, MQTT_EVENT_DELETED, MQTT_USER_EVENT
};
enum esp_mqtt_protocol_ver_t {
    MQTT_PROTOCOL_UNDEFINED, MQTT_PROTOCOL_V_3_1, MQTT_PROTOCOL_V_3_1_1,
    MQTT_PROTOCOL_V_5
};
struct esp_mqtt_event_t {
    esp_mqtt_event_id_t event_id{};
    esp_mqtt_client_handle_t client=nullptr;
    int msg_id=0,session_present=0;
    esp_mqtt_protocol_ver_t protocol_ver=MQTT_PROTOCOL_UNDEFINED;
};
