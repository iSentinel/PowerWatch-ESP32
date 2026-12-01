#include "configuration_view.hpp"
#include <cstdio>

namespace powerwatch::management {
namespace {
ConfigIntent intent(ConfigIntent value) {
    switch(value) {
    case ConfigIntent::enabled: case ConfigIntent::disabled:return value;
    default:return ConfigIntent::unknown;
    }
}
ProfileState profile(ProfileState value) {
    switch(value) {
    case ProfileState::missing: case ProfileState::invalid:
    case ProfileState::disabled: case ProfileState::configured:return value;
    default:return ProfileState::unknown;
    }
}
const char* name(ConfigIntent value) {
    switch(intent(value)) {
    case ConfigIntent::enabled:return "enabled";
    case ConfigIntent::disabled:return "disabled";
    default:return "unknown";
    }
}
const char* name(ProfileState value) {
    switch(profile(value)) {
    case ProfileState::missing:return "missing";
    case ProfileState::invalid:return "invalid";
    case ProfileState::disabled:return "disabled";
    case ProfileState::configured:return "configured";
    default:return "unknown";
    }
}
}
ConfigurationView configuration_view(const ConfigObservations& observations,
                                     std::uint64_t now) {
    ConfigurationView view{};
    for(std::size_t i=0;i<observations.size();++i) {
        const auto& o=observations[i];
        if(!o.available || now<o.observed_ms ||
           now-o.observed_ms>config_max_age_ms) continue;
        view.entries[i]={intent(o.intent),profile(o.profile)};
    }
    return view;
}
std::size_t configuration_json(const ConfigurationView& view,char* out,std::size_t cap) {
    if(!out || !cap) return 0;
    out[0]=0;
    constexpr const char* keys[]{"wifi","shelly","telegram","healthchecks","schedule"};
    static_assert(sizeof(keys)/sizeof(keys[0])==config_service_count);
    auto n=std::snprintf(out,cap,"{\"schema\":1,\"configuration\":{");
    if(n<0 || static_cast<std::size_t>(n)>=cap) { out[0]=0; return 0; }
    auto used=static_cast<std::size_t>(n);
    for(std::size_t i=0;i<view.entries.size();++i) {
        const auto& e=view.entries[i];
        n=std::snprintf(out+used,cap-used,"%s\"%s\":{\"intent\":\"%s\",\"profile\":\"%s\"}",
            i?",":"",keys[i],name(e.intent),name(e.profile));
        if(n<0 || static_cast<std::size_t>(n)>=cap-used) { out[0]=0; return 0; }
        used+=static_cast<std::size_t>(n);
    }
    if(cap-used<3) { out[0]=0; return 0; }
    out[used++]='}'; out[used++]='}'; out[used]=0;
    return used;
}
}
