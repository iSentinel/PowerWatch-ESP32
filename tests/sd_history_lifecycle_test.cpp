#include "sd_history_lifecycle.hpp"
#include <cassert>
#include <cstdio>

using namespace powerwatch::geek;
namespace {
struct Driver {
    bool mount_ok=true, unmount_ok=true;
    unsigned mounts=0,unmounts=0;
    bool mount_existing() { ++mounts; return mount_ok; }
    bool unmount() { ++unmounts; return unmount_ok; }
};
void success() {
    Driver d;
    SdHistoryLifecycle<Driver> owner(d);
    assert(owner.state()==SdHistoryState::idle);
    assert(!owner.begin(false,true) && !owner.end(true));
    assert(d.mounts==0 && d.unmounts==0);
    assert(owner.begin(true,true) && owner.state()==SdHistoryState::mounted);
    assert(!owner.begin(true,true) && d.mounts==1);
    assert(!owner.end(false) && d.unmounts==0);
    assert(owner.end(true) && owner.state()==SdHistoryState::closed);
    assert(!owner.end(true) && !owner.begin(true,true));
    assert(d.mounts==1 && d.unmounts==1);
}
void failures() {
    Driver d;
    SdHistoryLifecycle<Driver> probe(d);
    assert(!probe.begin(true,false) && probe.state()==SdHistoryState::locked);
    assert(!probe.begin(true,true) && d.mounts==0);
    d.mount_ok=false;
    SdHistoryLifecycle<Driver> mount(d);
    assert(!mount.begin(true,true) && mount.state()==SdHistoryState::locked);
    d.mount_ok=true;
    assert(!mount.begin(true,true) && !mount.end(true));
    assert(d.mounts==1 && d.unmounts==0);
    SdHistoryLifecycle<Driver> unmount(d);
    assert(unmount.begin(true,true));
    d.unmount_ok=false;
    assert(!unmount.end(true) && unmount.state()==SdHistoryState::locked);
    d.unmount_ok=true;
    assert(!unmount.end(true) && !unmount.begin(true,true));
    assert(d.mounts==2 && d.unmounts==1);
}
}
int main() {
    success(); failures();
    std::puts("SD history lifecycle: PASS (opt-in, probe gate, close gate, one attempt, terminal faults)");
}
