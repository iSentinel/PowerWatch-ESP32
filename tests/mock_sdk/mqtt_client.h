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

#include "esp_err.h"
enum esp_mqtt_transport_t { MQTT_TRANSPORT_UNKNOWN, MQTT_TRANSPORT_OVER_TCP,
                           MQTT_TRANSPORT_OVER_SSL };
constexpr auto MQTT_EVENT_ANY=static_cast<esp_mqtt_event_id_t>(-1);
struct esp_mqtt_client_config_t {
    struct {
        struct {
            const char* hostname=nullptr;
            esp_mqtt_transport_t transport=MQTT_TRANSPORT_UNKNOWN;
            unsigned port=0;
        } address;
        struct {
            esp_err_t (*crt_bundle_attach)(void*)=nullptr;
            bool skip_cert_common_name_check=false;
        } verification;
    } broker;
    struct { const char* client_id=nullptr; } credentials;
    struct {
        esp_mqtt_protocol_ver_t protocol_ver=MQTT_PROTOCOL_UNDEFINED;
        bool disable_clean_session=false;
        struct {
            const char* topic=nullptr;
            const char* msg=nullptr;
            int msg_len=0,qos=0,retain=0;
        } last_will;
        int keepalive=0;
    } session;
    struct { bool disable_auto_reconnect=false; int timeout_ms=0; } network;
    struct { int size=0,out_size=0; } buffer;
    struct { std::uint64_t limit=0; } outbox;
};
esp_mqtt_client_handle_t esp_mqtt_client_init(const esp_mqtt_client_config_t*);
esp_err_t esp_mqtt_client_register_event(esp_mqtt_client_handle_t,esp_mqtt_event_id_t,
                                         esp_event_handler_t,void*);
int esp_mqtt_client_get_outbox_size(esp_mqtt_client_handle_t);
esp_err_t esp_mqtt_client_unregister_event(esp_mqtt_client_handle_t,esp_mqtt_event_id_t,
                                           esp_event_handler_t);
esp_err_t esp_mqtt_client_destroy(esp_mqtt_client_handle_t);
