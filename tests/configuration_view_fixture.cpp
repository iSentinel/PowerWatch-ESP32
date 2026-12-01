#include "configuration_view.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace powerwatch::management;
namespace {
void emit(const ConfigurationView& v) {
    char out[configuration_json_capacity]{};
    const auto n=configuration_json(v,out,sizeof(out));
    assert(n && n==std::strlen(out));
    std::puts(out);
    for(std::size_t cap=1;cap<=n;++cap) {
        out[0]='x';
        assert(!configuration_json(v,out,cap) && !out[0]);
    }
    assert(configuration_json(v,out,n+1)==n);
    assert(!configuration_json(v,nullptr,sizeof(out)));
}
}
int main() {
    constexpr std::uint64_t now=100000;
    ConfigObservations observations{};
    emit(configuration_view(observations,now));
    observations[0]={ConfigIntent::enabled,ProfileState::configured,now,true};
    observations[1]={ConfigIntent::enabled,ProfileState::missing,now,true};
    observations[2]={ConfigIntent::disabled,ProfileState::invalid,now,true};
    observations[3]={ConfigIntent::unknown,ProfileState::disabled,now-60000,true};
    observations[4]={ConfigIntent::disabled,ProfileState::configured,now,true};
    emit(configuration_view(observations,now));
    observations[0].observed_ms=now+1;
    observations[1].observed_ms=now-60001;
    observations[2].available=false;
    observations[3].intent=static_cast<ConfigIntent>(255);
    observations[3].profile=static_cast<ProfileState>(255);
    auto view=configuration_view(observations,now);
    view.entries[4]={static_cast<ConfigIntent>(255),static_cast<ProfileState>(255)};
    emit(view);
}
