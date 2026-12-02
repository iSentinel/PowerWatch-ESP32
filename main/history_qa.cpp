#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#if defined(CONFIG_POWERWATCH_HISTORY_QA) && CONFIG_POWERWATCH_HISTORY_QA
#include "history_collector.hpp"

namespace {
using namespace powerwatch;
using namespace powerwatch::graphics;
constexpr IPv4 meter{192,168,1,23};
constexpr std::uint64_t boot=7;
static_assert(sizeof(HistoryCollector)<=4096);
static_assert(sizeof(HistoryProjection)<=1280);
HistoryCollector history(meter,boot,true);
HistoryProjection projection{};
bool ran=false;

BoundMeasurement reading(std::uint64_t now) {
    BoundMeasurement sample{};
    sample.target=meter;
    sample.snapshot.published_ms=now;
    sample.snapshot.observation={{{{230,true},{220,true},{0,true}}},now,true};
    return sample;
}
bool count_bytes(void* context,const std::uint8_t*,std::size_t count) {
    auto& total=*static_cast<std::size_t*>(context);
    if (count>report_png_size-total) return false;
    total+=count;
    return true;
}
}
extern "C" bool pw_history_qa() {
    if (ran) return false;
    ran=true;
    if (history.step(reading(5000),5000,true)!=CollectionResult::measured ||
        history.step({},10000,false)!=CollectionResult::missing ||
        history.step(reading(15000),15000,true)!=CollectionResult::measured ||
        !history.project(15000,15000,5,projection)) return false;
    if (projection.count!=3 || projection.elapsed[2]!=10 ||
        projection.samples[0][2]!=0 || projection.samples[1][0]!=missing_voltage ||
        projection.samples[2][0]!=2300) return false;
    std::size_t total=0;
    return voltage_report_png(projection.view(),count_bytes,&total) &&
           total==report_png_size;
}
#endif
