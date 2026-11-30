#include "wifi_record.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace powerwatch;
    WifiRecord r{};
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    r[0] = 1;
    assert(inspect_wifi_record(r) == WifiRecordState::disabled);
    r[4] = 'A';
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    r[1] = 1; r[2] = 1; r[3] = 8;
    for (unsigned i = 0; i < 8; ++i) r[36+i] = 'p';
    assert(inspect_wifi_record(r) == WifiRecordState::enabled);
    r[5] = 'B';
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    r[5] = 0; r[36] = 0;
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    r[36] = 127;
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    r[36] = 'p'; r[44] = 'p';
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    r[44] = 0; r[2] = 33;
    assert(inspect_wifi_record(r) == WifiRecordState::invalid);
    std::puts("Wi-Fi record: PASS (9 cases)");
}
