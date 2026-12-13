#include "voltage_history.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

static Observation sample(std::uint64_t at,float volts=230.0F) {
    return {{{{volts,true},{0,true},{0,false}}},at,true};
}

int main() {
    static_assert(sizeof(VoltageHistory<120>)<=2048,"RAM budget");
    VoltageHistory<3> history;
    HistoryReading row{};
    assert(!history.at(0,row));
    assert(history.append(sample(100),100));
    assert(history.at(0,row));
    assert(row.valid_mask==3 && row.decivolts[0]==2300 && row.decivolts[1]==0);
    assert(!history.append(sample(100),100));
    assert(!history.append(sample(99),100));
    assert(!history.append(sample(101),100));
    assert(!history.append(sample(101),4102));
    assert(history.append(sample(101,231),4101));
    assert(history.append(sample(102,232),102));
    assert(history.append(sample(103,233),103));
    assert(history.size()==3 && history.at(0,row) && row.observed_ms==101);
    assert(history.at(2,row) && row.decivolts[0]==2330);
    auto invalid=sample(104);
    invalid.received=false;
    assert(!history.append(invalid,104));
    invalid=sample(104,std::numeric_limits<float>::quiet_NaN());
    assert(!history.append(invalid,104));
    invalid=sample(104,401);
    assert(!history.append(invalid,104));
    invalid=sample(104,-1);
    assert(!history.append(invalid,104));
    invalid=sample(104);
    invalid.phases={};
    assert(!history.append(invalid,104));
    assert(!history.at(3,row) && row.valid_mask==0);
    assert(history.at(2,row) && row.observed_ms==103);
    VoltageHistory<> full;
    for (std::uint64_t t=1;t<=10000;++t) assert(full.append(sample(t),t));
    assert(full.size()==120 && full.at(0,row) && row.observed_ms==9881);
    assert(full.at(119,row) && row.observed_ms==10000);
    std::printf("Voltage history: PASS (host RAM %zu bytes)\n",sizeof(full));
}
