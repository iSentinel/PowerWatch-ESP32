#include "reply_token.hpp"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace powerwatch;

int main() {
    OkReply split;
    assert(!split.matches());
    split.consume("O", 1);
    assert(!split.matches());
    split.consume("K", 1);
    assert(split.matches());
    split.consume(nullptr, 0);
    assert(split.matches());
    split.consume("\n", 1);
    assert(!split.matches());
    OkReply wrong;
    wrong.consume("NO", 2);
    assert(!wrong.matches());
    OkReply extra;
    extra.consume("OK!", 3);
    assert(!extra.matches());
    OkReply huge;
    huge.consume("O", std::numeric_limits<std::size_t>::max());
    assert(!huge.matches());
    OkReply good;
    good.consume("OK", 2);
    assert(good.matches());
    assert(healthchecks_accepted(true, true, 200, good.matches()));
    assert(!healthchecks_accepted(true, true, 201, good.matches()));
    assert(!healthchecks_accepted(false, true, 200, good.matches()));
    assert(!healthchecks_accepted(true, false, 200, good.matches()));
    assert(!healthchecks_accepted(true, true, 200, wrong.matches()));
    std::puts("Healthchecks response token: PASS (13 cases)");
}
