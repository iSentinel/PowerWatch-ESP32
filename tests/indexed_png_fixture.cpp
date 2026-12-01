#include "indexed_png.hpp"
#include <cassert>
#include <cstdio>
using namespace powerwatch::graphics;
namespace {
constexpr Rgb palette[]={{5,12,20},{32,210,160},{230,180,50},{240,245,250}};
struct Context { unsigned rows=0; bool invalid=false; };
bool row(void* ctx,unsigned y,std::uint8_t* pixels,std::size_t n) {
    auto& c=*static_cast<Context*>(ctx);
    ++c.rows;
    for (std::size_t x=0;x<n;++x)
        pixels[x]=c.invalid?4:static_cast<std::uint8_t>((x+y)%4);
    return true;
}
bool file_sink(void* ctx,const std::uint8_t* p,std::size_t n) {
    return std::fwrite(p,1,n,static_cast<std::FILE*>(ctx))==n;
}
struct Counter { std::size_t bytes=0, limit=1000000; };
bool count_sink(void* ctx,const std::uint8_t*,std::size_t n) {
    auto& c=*static_cast<Counter*>(ctx);
    if (n>c.limit-c.bytes) return false;
    c.bytes+=n; return true;
}
}
int main(int argc,char** argv) {
    assert(argc==2);
    Context c{};
    auto* out=std::fopen(argv[1],"wb");
    assert(out && indexed_png(7,5,palette,4,row,&c,file_sink,out));
    assert(std::ftell(out)==static_cast<long>(indexed_png_size(7,5,4)));
    assert(std::fclose(out)==0 && c.rows==5);
    Counter counter{};
    c={};
    assert(indexed_png(800,600,palette,4,row,&c,count_sink,&counter));
    assert(c.rows==600 && counter.bytes==indexed_png_size(800,600,4) && counter.bytes<260000);
    c={}; counter={};
    assert(indexed_png(1,1,palette,1,row,&c,count_sink,&counter));
    assert(counter.bytes==indexed_png_size(1,1,1));
    assert(!indexed_png_size(801,1,4) && !indexed_png_size(1,0,4) &&
           !indexed_png_size(1,1,17));
    c={}; counter={};
    assert(!indexed_png(801,1,palette,4,row,&c,count_sink,&counter));
    assert(!indexed_png(1,0,palette,4,row,&c,count_sink,&counter));
    assert(!indexed_png(1,1,palette,17,row,&c,count_sink,&counter));
    assert(!counter.bytes && !c.rows);
    c.invalid=true;
    assert(!indexed_png(7,5,palette,4,row,&c,count_sink,&counter) && c.rows==1);
    counter={0,100}; c={};
    assert(!indexed_png(800,600,palette,4,row,&c,count_sink,&counter));
    assert(c.rows<=1 && counter.bytes<=100);
    std::puts("Indexed PNG: PASS (bounded streaming, invalid rows, sink failure)");
}
