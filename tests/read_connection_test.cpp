#include "read_connection.hpp"
#include "management_workspace.hpp"
#include <thread>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace powerwatch::management;
namespace {
constexpr PeerEvidence peer{1,2,3,true,true,true,true};
constexpr std::string_view host="powerwatch.invalid";
constexpr std::string_view request="GET /api/v1/status HTTP/1.1\r\nHost: powerwatch.invalid\r\n\r\n";
struct Driver {
    PeerEvidence evidence=peer;
    std::uint64_t now=1000;
    unsigned reads=0,writes=0,closes=0,fault=0;
    std::size_t offset=0,fragment=7;
    std::string input{request},output;
    PeerEvidence current() const { return evidence; }
    std::uint64_t now_ms() const { return now; }
    std::size_t read(char* dest,std::size_t cap) {
        ++reads;
        if(fault==1) return 0;
        if(fault==2) return cap+1;
        if(fault==3) now+=1001;
        if(fault==4) evidence.reader_role=false;
        if(fault==5) --now;
        const auto n=std::min({cap,fragment,input.size()-offset});
        std::memcpy(dest,input.data()+offset,n);
        offset+=n;
        return n;
    }
    std::size_t write(std::string_view bytes) {
        ++writes; output.append(bytes); return bytes.size();
    }
    bool close() { ++closes; return fault!=6; }
};
void run(Driver& driver,bool expected,bool response_expected) {
    ReadSession session;
    assert(session.begin(peer,1000));
    StatusSnapshot snapshots;
    DeviceStatus status{};
    status.uptime_ms=1000; status.network=true; status.voltage={2302,0,no_voltage};
    assert(snapshots.publish(status));
    RequestFrame frame;
    ReadResponse response{};
    response.body.fill('x');
    assert(read_connection(session,driver,host,snapshots,frame,response)==expected);
    assert(driver.closes==1);
    assert((driver.writes>0)==response_expected);
    assert(frame.state()==FrameState::rejected);
    assert(!response.header_size && !response.body_size);
    for(char c:response.body) assert(!c);
    assert(!session.receive_allowed(peer,driver.now));
}
void normal() {
    for(auto fragment:{1U,7U,512U}) {
        Driver driver; driver.fragment=fragment;
        run(driver,true,true);
        assert(driver.output.find("HTTP/1.1 200 OK")==0);
        assert(driver.output.find("230.2")!=std::string::npos);
    }
    Driver late;
    late.fragment=request.size();
    late.input+=request;
    run(late,true,true);
    assert(late.reads==1 && late.offset==request.size());
}
void failures() {
    for(unsigned fault=1;fault<=6;++fault) {
        Driver driver; driver.fault=fault;
        run(driver,false,fault==6);
    }
    Driver pipeline; pipeline.fragment=512; pipeline.input+=request;
    run(pipeline,false,false);
    Driver wrong; wrong.input="GET / HTTP/1.1\r\nHost: wrong.invalid\r\n\r\n";
    run(wrong,false,false);
    Driver truncated; truncated.input.pop_back();
    run(truncated,false,false);
}
void slot_lifecycle() {
    ManagementWorkspace workspace;
    DeviceStatus status{}; status.uptime_ms=1000;
    assert(workspace.snapshots.publish(status));
    for(unsigned i=0;i<3;++i) {
        ConnectionSlot::Lease lease(workspace.connection);
        assert(lease);
        std::thread contender([&] {
            ConnectionSlot::Lease denied(workspace.connection);
            assert(!denied);
        });
        contender.join();
        Driver driver; driver.evidence.connection=i+1;
        if(i==1) driver.fault=1;
        assert(lease.serve(driver,host,workspace.snapshots)==(i!=1));
        assert(driver.closes==1);
        assert(!lease.serve(driver,host,workspace.snapshots));
        assert(driver.closes==1);
    }
    assert(workspace.connection.state()==ConnectionSlot::State::idle);
    {
        ConnectionSlot::Lease lease(workspace.connection);
        Driver driver; driver.fault=6;
        assert(!lease.serve(driver,host,workspace.snapshots));
    }
    assert(workspace.connection.state()==ConnectionSlot::State::locked);
    ConnectionSlot::Lease locked(workspace.connection);
    assert(!locked);
}
void slot_retirement() {
    ConnectionSlot slot;
    {
        ConnectionSlot::Lease lease(slot);
        assert(lease && lease.retire(true));
        assert(!lease.retire(true));
    }
    assert(slot.state()==ConnectionSlot::State::idle);
    {
        ConnectionSlot::Lease lease(slot);
        assert(lease);
    }
    assert(slot.state()==ConnectionSlot::State::locked);
    ConnectionSlot failed;
    {
        ConnectionSlot::Lease lease(failed);
        assert(lease && !lease.retire(false));
    }
    assert(failed.state()==ConnectionSlot::State::locked);
}
}
int main() {
    normal(); failures(); slot_lifecycle(); slot_retirement();
    std::puts("Read connection: PASS (fragmented request, exact parser, revocation, time, close, no second request, exclusive slot reuse/lock)");
}
