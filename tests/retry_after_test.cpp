#include "retry_after.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    using powerwatch::retry_after_ms;
    assert(retry_after_ms("0") == 0);
    assert(retry_after_ms("1") == 1000);
    assert(retry_after_ms("120") == 120000);
    assert(retry_after_ms("") == 0);
    assert(retry_after_ms("-1") == 0);
    assert(retry_after_ms("1.5") == 0);
    assert(retry_after_ms("Wed, 21 Oct 2015 07:28:00 GMT") == 0);
    assert(retry_after_ms("18446744073709551615") ==
           std::numeric_limits<std::uint64_t>::max()/1000*1000);
    assert(retry_after_ms("1844674407370955161x") == 0);
    std::puts("Retry-After parser: PASS (9 cases)");
}
