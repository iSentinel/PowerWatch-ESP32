#include "diagnostic_cadence.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    powerwatch::DiagnosticCadence cadence(60000);
    assert(cadence.due(0));
    assert(!cadence.due(0));
    assert(!cadence.due(59999));
    assert(cadence.due(60000));
    assert(!cadence.due(60001));
    assert(cadence.due(3600000));
    assert(!cadence.due(3600001));
    assert(cadence.due(1));
    assert(!cadence.due(2));
    assert(cadence.due(std::numeric_limits<std::uint64_t>::max()));
    assert(!cadence.due(std::numeric_limits<std::uint64_t>::max()));
    std::puts("Diagnostic cadence: PASS (11 cases)");
}
