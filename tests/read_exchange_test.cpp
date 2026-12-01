#include "read_exchange.hpp"
#include <cassert>
#include <cstdio>
#include <string>
using namespace powerwatch::management;
namespace {
constexpr PeerEvidence peer{1,2,3,true,true,true,true};
struct Driver {
    PeerEvidence evidence=peer;
    std::uint64_t now=1000;
    unsigned writes=0, fault=0;
    std::string bytes;
    PeerEvidence current() const { return evidence; }
    std::uint64_t now_ms() const { return now; }
    std::size_t write(std::string_view data) {
        ++writes;
        assert(data.size()<=512);
        if(fault==1) return data.size()-1;
        bytes.append(data);
        if(fault==2) evidence.reader_role=false;
        if(fault==3) now+=251;
        if(fault==4) --now;
        if(fault==5) ++evidence.policy_revision;
        return data.size();
    }
};
void erased(const ReadResponse& response) {
    assert(!response.header_size && !response.body_size && response.status==503);
    for(char c:response.header) assert(!c);
    for(char c:response.body) assert(!c);
}
void normal() {
    StatusSnapshot snapshots;
    DeviceStatus s{};
    s.network=true; s.uptime_ms=1000; s.voltage={2302,0,no_voltage};
    assert(snapshots.publish(s));
    ReadResponse workspace{};
    Driver driver; ReadSession session;
    assert(session.begin(peer,1000));
    assert(read_exchange(session,driver,"GET","/",snapshots,workspace));
    assert(driver.bytes.find("HTTP/1.1 200 OK")==0);
    assert(driver.bytes.find("230.2")!=std::string::npos);
    assert(driver.writes>2); erased(workspace);
    const auto writes=driver.writes;
    assert(!read_exchange(session,driver,"GET","/",snapshots,workspace));
    assert(driver.writes==writes); erased(workspace);
    ReadSession stale;
    driver.now=2001; driver.bytes.clear();
    assert(stale.begin(peer,2001));
    assert(read_exchange(stale,driver,"GET","/api/v1/status",snapshots,workspace));
    assert(driver.bytes.find("HTTP/1.1 503")==0);
    assert(driver.bytes.substr(driver.bytes.find("\r\n\r\n")+4).empty());
    erased(workspace);
}
void failure() {
    for(unsigned fault=1;fault<=5;++fault) {
        StatusSnapshot snapshots;
        DeviceStatus s{}; s.uptime_ms=1000;
        assert(snapshots.publish(s));
        ReadResponse workspace{};
        Driver driver; driver.fault=fault;
        ReadSession session;
        assert(session.begin(peer,1000));
        assert(!read_exchange(session,driver,"GET","/",snapshots,workspace));
        assert(driver.writes==1); erased(workspace);
        assert(!session.send_allowed(peer,1001));
    }
    StatusSnapshot snapshots;
    ReadResponse workspace{};
    workspace.body.fill('x');
    Driver driver;
    ReadSession denied;
    assert(!read_exchange(denied,driver,"GET","/",snapshots,workspace));
    assert(!driver.writes); erased(workspace);
}
}
int main() {
    normal(); failure();
    std::puts("Read exchange: PASS (single response, stale, partial write, revoked, deadline, rollback, erase)");
}
