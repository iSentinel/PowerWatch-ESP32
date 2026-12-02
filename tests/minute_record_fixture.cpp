#include "minute_record.hpp"
#include <cassert>
#include <iostream>

using namespace powerwatch::graphics;
int main() {
    MinuteBytes b{};
    while (std::cin.read(reinterpret_cast<char*>(b.data()),b.size())) {
        MinuteRecord r{};
        MinuteBytes out{};
        if (!decode_minute(b,r)) {
            assert(r.boot==0 && r.minute.points==0);
            std::cout.put('N');
        } else {
            assert(encode_minute(r,out) && out==b);
            std::cout.put('Y');
            std::cout.write(reinterpret_cast<const char*>(out.data()),out.size());
        }
    }
    return std::cin.eof() && std::cin.gcount()==0 ? 0 : 1;
}
