#pragma once
#include "dispatch.hpp"
#include "https_transport.hpp"

namespace powerwatch {
// Called only by an exclusive transport owner, never by a cancellation task.
inline TransportReport execute_dispatch(const Dispatch& dispatch, bool network,
                                        bool time_valid,
                                        const std::atomic_bool& cancel,HttpsLiveGate gate=nullptr) {
    if (dispatch.request.action != RequestAction::start ||
        dispatch.request.token == 0 ||
        (dispatch.request.service != Service::healthchecks &&
         dispatch.request.service != Service::custom_url)) {
        // SvitloBot response contract has not been qualified. Never send it.
        return {false, true, true};
    }
    // Independently reject a missing terminator before calling the C API.
    if (dispatch.endpoint.back() != 0) return {false, true, true};
    const auto r = https_get(dispatch.endpoint.data(), network, time_valid, cancel,gate);
    return {r.error == ESP_OK, r.cleanup_ok, r.rejected, r.body_exact_ok,
            r.status, r.retry_after_ms};
}
}
