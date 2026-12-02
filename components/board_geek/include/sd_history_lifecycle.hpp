#pragma once

namespace powerwatch::geek {
enum class SdHistoryState { idle, mounted, closed, locked };

// Single synchronous owner for one mount attempt per boot. Driver owns
// physical resources and must mount an existing filesystem without format.
// No destructor I/O: caller explicitly closes all files before unmount.
template<class Driver>
class SdHistoryLifecycle {
public:
    explicit SdHistoryLifecycle(Driver& driver) : driver_(driver) {}
    SdHistoryLifecycle(const SdHistoryLifecycle&)=delete;
    SdHistoryLifecycle& operator=(const SdHistoryLifecycle&)=delete;

    bool begin(bool opt_in,bool probe_clean) {
        if (state_!=SdHistoryState::idle || !opt_in) return false;
        if (!probe_clean || !driver_.mount_existing()) return lock();
        state_=SdHistoryState::mounted;
        return true;
    }

    bool end(bool all_files_closed) {
        if (state_!=SdHistoryState::mounted || !all_files_closed) return false;
        if (!driver_.unmount()) return lock();
        state_=SdHistoryState::closed;
        return true;
    }

    SdHistoryState state() const { return state_; }
private:
    bool lock() { state_=SdHistoryState::locked; return false; }
    Driver& driver_;
    SdHistoryState state_=SdHistoryState::idle;
};
}
