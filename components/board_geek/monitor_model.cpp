#include "monitor_model.hpp"
#include <cmath>

namespace powerwatch {
namespace {
void format_phase(std::array<char,10>& text, Phase phase, bool fresh) {
    if (!fresh || !phase.valid || !std::isfinite(phase.volts) ||
        phase.volts < 0 || phase.volts > 400) {
        text = {'-', '-', '.', '-', ' ', 'V'};
        return;
    }
    const auto tenth = static_cast<unsigned>(std::lround(phase.volts*10));
    const auto volts = tenth / 10;
    text.fill(0);
    unsigned pos = 0;
    if (volts >= 100) text[pos++] = static_cast<char>('0' + volts/100);
    if (volts >= 10) text[pos++] = static_cast<char>('0' + volts/10%10);
    text[pos++] = static_cast<char>('0' + volts%10);
    text[pos++] = '.';
    text[pos++] = static_cast<char>('0' + tenth%10);
    text[pos++] = ' ';
    text[pos] = 'V';
}
}
MonitorModel monitor_model(const Observation& sample, MainsState confirmed,
                           std::uint64_t now, bool admitted, bool network) {
    MonitorModel out{};
    out.network = network;
    const bool fresh = admitted && network && sample.received &&
        now >= sample.observed_ms && now-sample.observed_ms <= 15000;
    for (unsigned i=0;i<out.voltage.size();++i)
        format_phase(out.voltage[i],sample.phases[i],fresh);
    if (!fresh) return out;
    auto checked = sample;
    for (auto& p : checked.phases)
        if (p.volts > 400) p.valid = false;
    const auto measured = classify(checked,now,15000,30);
    if (measured == MainsState::unknown) return out;
    if (measured != confirmed) {
        out.status = MonitorStatus::pending;
        return out;
    }
    switch (confirmed) {
        case MainsState::present: out.status=MonitorStatus::present; break;
        case MainsState::partial: out.status=MonitorStatus::partial; break;
        case MainsState::absent: out.status=MonitorStatus::absent; break;
        default: break;
    }
    return out;
}
}
