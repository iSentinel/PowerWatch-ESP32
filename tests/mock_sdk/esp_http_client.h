#pragma once
#include "esp_err.h"

struct MockClient;
using esp_http_client_handle_t = MockClient*;
enum { HTTP_EVENT_ON_DATA, HTTP_EVENT_REDIRECT, HTTP_EVENT_ON_FINISH,
       HTTP_EVENT_ON_HEADER };
struct esp_http_client_event_t {
    int event_id;
    void* user_data;
    void* data;
    int data_len;
    char* header_key;
    char* header_value;
};
enum { HTTP_METHOD_GET, HTTP_TRANSPORT_OVER_SSL };
struct esp_http_client_config_t {
    const char* url;
    int method;
    int transport_type;
    esp_err_t (*crt_bundle_attach)(void*);
    bool skip_cert_common_name_check;
    bool disable_auto_redirect;
    int max_authorization_retries;
    bool is_async;
    int timeout_ms;
    int buffer_size;
    int buffer_size_tx;
    esp_err_t (*event_handler)(esp_http_client_event_t*);
    void* user_data;
};
esp_http_client_handle_t esp_http_client_init(const esp_http_client_config_t*);
esp_err_t esp_http_client_perform(esp_http_client_handle_t);
int esp_http_client_get_status_code(esp_http_client_handle_t);
esp_err_t esp_http_client_cleanup(esp_http_client_handle_t);
