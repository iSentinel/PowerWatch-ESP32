#include "hybrid_nvs.hpp"
#include "nvs.h"

namespace powerwatch {
bool load_hybrid_profile(bool admitted,HybridProfile& out) {
    out={};
    if (!admitted) return false;
    nvs_handle_t handle{};
    if (nvs_open("pw_hybrid",NVS_READONLY,&handle)!=ESP_OK) return false;
    HybridRecord bytes{};
    std::size_t size=bytes.size();
    const bool ok=nvs_get_blob(handle,"profile",bytes.data(),&size)==ESP_OK &&
                  size==bytes.size() && decode_hybrid(bytes,out);
    nvs_close(handle);
    auto* wipe=static_cast<volatile std::uint8_t*>(bytes.data());
    for (std::size_t i=0;i<bytes.size();++i) wipe[i]=0;
    return ok;
}
}
