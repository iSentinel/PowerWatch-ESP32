#pragma once
#include "history_ring.hpp"
#include "bound_measurement.hpp"

namespace powerwatch::graphics {
// Pure conversion of a copied, admitted worker snapshot. The boot scope
// and current admission are supplied by the caller, not inferred here.
bool history_point(const BoundMeasurement& input,const IPv4& meter,
                   std::uint64_t boot,std::uint64_t now_ms,bool admitted,
                   HistoryPoint& out);
}
