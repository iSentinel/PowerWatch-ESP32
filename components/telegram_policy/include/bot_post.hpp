#pragma once
#include "bot_request.hpp"
#include "esp_err.h"
#include <atomic>

namespace powerwatch {
constexpr std::size_t bot_body_limit=16384;
using LiveBotGate = bool (*)(void*);
struct BotPostResult {
    esp_err_t error=ESP_FAIL;
    int status=0;
    std::size_t size=0;
    bool authenticated_complete=false;
    bool cleanup_ok=true;
};

// One manually framed POST. Caller owns a private response buffer and
// must clear it after decoding. No retries, redirects or live auto-start.
BotPostResult bot_post(const BotRequest& request,std::string_view token,
                       char* body,std::size_t capacity,bool network,bool time,
                       const std::atomic_bool& cancel,
                       LiveBotGate gate=nullptr,void* context=nullptr);
}
