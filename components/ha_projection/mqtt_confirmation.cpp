#include "mqtt_confirmation.hpp"

namespace powerwatch::ha {
bool MqttConfirmation::bind(PublicationTicket ticket,int packet_id) {
    if(rejected_ || !generation_ || pending_.ordinal ||
       !remaining_ids() || ticket.connection!=generation_ ||
       ticket.ordinal!=used_+1 || packet_id<=0 || packet_id>65535)
        return reject();
    const auto id=static_cast<unsigned>(packet_id);
    // First packet may start at any valid ID. Thereafter require exactly
    // the next ID; wrap, gaps and reuse are all terminal failures.
    if(used_ && id!=last_id_+1) return reject();
    last_id_=id;
    ++used_;
    pending_=ticket;
    return true;
}
bool MqttConfirmation::confirm(std::uint64_t generation,int packet_id,
                               PublicationTicket& out) {
    out={};
    if(rejected_ || !pending_.ordinal || generation!=generation_ ||
       packet_id<=0 || packet_id>65535 ||
       last_id_!=static_cast<unsigned>(packet_id))
        return reject();
    out=pending_;
    pending_={};
    return true;
}
}
