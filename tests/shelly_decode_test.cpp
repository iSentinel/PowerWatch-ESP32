#include "shelly_decode.hpp"
#include <cassert>
#include <cstdio>
#include <string>

using namespace powerwatch;
int main() {
    auto read = decode_em_status(R"({"id":0,"a_voltage":231.2,"b_voltage":228,"c_voltage":230})", 100);
    assert(read.result == ShellyDecode::ok);
    assert(read.observation.phases[0].volts > 231);
    assert(classify(read.observation, 100, 15000, 30) == MainsState::present);
    assert(classify(read.observation, 15101, 15000, 30) == MainsState::unknown);
    read = decode_em_status(R"({"id":0,"a_voltage":0,"b_voltage":0,"c_voltage":0})", 100);
    assert(classify(read.observation, 100, 15000, 30) == MainsState::absent);
    read = decode_em_status(R"({"id":0,"a_voltage":null,"b_voltage":0,"c_voltage":0})", 100);
    assert(!read.observation.phases[0].valid);
    assert(classify(read.observation, 100, 15000, 30) == MainsState::unknown);
    read = decode_em_status(R"({"id":0,"a_voltage":0,"b_voltage":230,"c_voltage":230})", 100);
    assert(classify(read.observation, 100, 15000, 30) == MainsState::partial);
    read = decode_em_status(R"({"id":0,"a_voltage":0,"b_voltage":0,"c_voltage":0,"errors":["power_meter_failure"]})", 100);
    assert(read.result == ShellyDecode::component_error && !read.observation.received);
    read = decode_em_status(R"({"id":0,"a_voltage":230,"a_errors":["out_of_range:voltage"],"b_voltage":230,"c_voltage":230})", 100);
    assert(!read.observation.phases[0].valid && read.observation.phases[1].valid);
    read = decode_em_status(R"({"id":0,"a_voltage":-1,"b_voltage":401,"c_voltage":1e999})", 100);
    for (const auto& p : read.observation.phases) assert(!p.valid);
    read = decode_em_status(R"({"id":0,"a_voltage":"230","b_voltage":true})", 100);
    for (const auto& p : read.observation.phases) assert(!p.valid);
    read = decode_em_status(R"({"id":0,"a_voltage":230,"a_flags":["undervoltage"]})", 100);
    assert(read.observation.phases[0].valid);
    for (auto input : {"", "{}", "[]", R"({"id":1})", R"({"id":0,"error":{}})",
                        R"({"id":0,"id":0})", R"({"id":0,"a_voltage":0,"a_voltage":230})",
                        R"({"id":0} trailing)", R"({"id":0,"a_voltage\u0000":0})",
                        R"({"id":0,"x":[[[[[[[[0]]]]]]]]})"}) {
        assert(decode_em_status(input, 100).result == ShellyDecode::malformed);
    }
    assert(decode_em_status(std::string(4097, ' '), 100).result == ShellyDecode::malformed);
    assert(decode_em_status("{\"id\":0} \r\n", 100).result == ShellyDecode::ok);
    assert(decode_em_status(std::string_view("{\"id\":0}\0", 9), 100).result == ShellyDecode::malformed);
    std::puts("Shelly EM.GetStatus decoder: PASS");
}
