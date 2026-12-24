#pragma once
#include "bot_request.hpp"
#include "esp_err.h"
#include <atomic>

namespace powerwatch {
constexpr std::size_t bot_body_limit=16384;
constexpr std::size_t bot_upload_limit=256*1024;
struct BotPostResult {
    esp_err_t error=ESP_FAIL;
    int status=0;
    std::size_t size=0;
    bool authenticated_complete=false;
    bool cleanup_ok=true;
};

// Takes the next piece of a request body. False: stop, the send has failed.
using BotSink=bool (*)(void*,const std::uint8_t*,std::size_t);
// Body that is made while it is sent, for example an image that would not
// fit in memory. write must give exactly size bytes.
struct BotUpload {
    std::string_view method{};
    const char* content_type=nullptr;
    std::size_t size=0;
    bool (*write)(const void* source,BotSink sink,void* context)=nullptr;
    const void* source=nullptr;
};

// One manually framed POST. Caller owns a private response buffer and
// must clear it after decoding. No retries, redirects or live auto-start.
BotPostResult bot_post(const BotRequest& request,std::string_view token,
                       char* body,std::size_t capacity,bool network,bool time,
                       const std::atomic_bool& cancel);
// The same for a photo or a file, with more time for the larger body.
BotPostResult bot_upload(const BotUpload& upload,std::string_view token,
                         char* body,std::size_t capacity,bool network,bool time,
                         const std::atomic_bool& cancel);
}
