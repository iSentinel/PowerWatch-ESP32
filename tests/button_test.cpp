#include "button.hpp"
#include <cassert>
#include <cstdio>

int main() {
    powerwatch::ButtonDebounce button(40);
    assert(!button.update(false, 0));
    assert(!button.update(true, 10));
    assert(!button.update(false, 20));
    assert(!button.update(true, 30));
    assert(!button.update(true, 69));
    assert(button.update(true, 70));
    assert(!button.update(true, 200));
    assert(!button.update(false, 210));
    assert(!button.update(false, 250));
    assert(!button.update(true, 260));
    assert(button.update(true, 300));
    powerwatch::ButtonDebounce held(40);
    assert(!held.update(true, 0));
    assert(!held.update(true, 100));
    assert(!held.update(false, 110));
    assert(!held.update(false, 150));
    assert(!held.update(true, 160));
    assert(held.update(true, 200));
    assert(!held.update(true, 1));
    std::puts("Button debounce: PASS (18 cases)");
}
