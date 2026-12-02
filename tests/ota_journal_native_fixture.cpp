#include "ota_journal.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace powerwatch::ota;
    JournalRecord input{};
    while (std::cin.read(reinterpret_cast<char*>(input.data()),input.size())) {
        OtaJournal j{};
        JournalRecord output{};
        if (!decode_journal(input,j)) {
            assert(!valid_journal(j));
            std::cout.put('N');
            continue;
        }
        assert(encode_journal(j,output));
        assert(input==output);
        std::cout.put('Y');
        std::cout.write(reinterpret_cast<const char*>(output.data()),output.size());
    }
    return std::cin.eof() && std::cin.gcount()==0 ? 0 : 1;
}
