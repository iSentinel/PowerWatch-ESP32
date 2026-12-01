#include "photo_multipart.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::graphics;
namespace {
bool file_sink(void* ctx,const std::uint8_t* bytes,std::size_t n) {
    return std::fwrite(bytes,1,n,static_cast<std::FILE*>(ctx))==n;
}
struct Counter { std::size_t total=0,limit=0; };
bool limited(void* ctx,const std::uint8_t*,std::size_t n) {
    auto& c=*static_cast<Counter*>(ctx);
    if (n>c.limit-c.total) return false;
    c.total+=n;
    return true;
}
}
int main(int argc,char** argv) {
    assert(argc==3);
    VoltageSample samples[]={{2300,2200,0},{2400,missing_voltage,0},
                             {missing_voltage,2400,4000},{2500,2500,4000},
                             {2500,missing_voltage,0}};
    VoltageReport report{samples,5};
    constexpr std::int64_t chat=-123;
    const auto size=photo_body_size(chat);
    assert(size>report_png_size && size<report_png_size+512);
    auto* file=std::fopen(argv[1],"wb");
    assert(file && stream_photo_body(chat,report,file_sink,file));
    assert(std::ftell(file)==static_cast<long>(size) && std::fclose(file)==0);
    Counter c{0,size};
    assert(stream_photo_body(chat,report,limited,&c) && c.total==size);
    c={0,size-1};
    assert(!stream_photo_body(chat,report,limited,&c) && c.total<size);
    c={0,0};
    assert(!stream_photo_body(chat,report,limited,&c) && !c.total);
    c={0,size};
    assert(!stream_photo_body(123,report,limited,&c) && !c.total);
    assert(!stream_photo_body(chat,{},limited,&c) && !c.total);
    assert(!photo_body_size(0) && !photo_body_size(-4503599627370496LL));
    const auto edit_size=photo_body_size(chat,42);
    file=std::fopen(argv[2],"wb");
    assert(file && stream_photo_body(chat,report,file_sink,file,42));
    assert(std::ftell(file)==static_cast<long>(edit_size) && std::fclose(file)==0);
    c={0,edit_size};
    assert(stream_photo_body(chat,report,limited,&c,42) && c.total==edit_size);
    c={0,edit_size-1};
    assert(!stream_photo_body(chat,report,limited,&c,42));
    c={0,edit_size};
    assert(!stream_photo_body(chat,report,limited,&c,-1) && !c.total);
    assert(!photo_body_size(chat,4503599627370496LL));
    assert(photo_body_size(-4503599627370495LL,4503599627370495LL));
    std::printf("Photo edit multipart: PASS (exact %zu bytes)\n",edit_size);
    std::printf("Photo multipart: PASS (exact %zu bytes, bounded stream, failures)\n",size);
}
