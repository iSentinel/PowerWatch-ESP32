#include "mqtt_confirmation.hpp"

namespace powerwatch::ha {
bool MqttConfirmation::bind(PublicationTicket ticket,int packet_id) {
    if(rejected_ || !generation_ || pending_.ordinal ||
       used_==ids_.size() || ticket.connection!=generation_ ||
       ticket.ordinal!=used_+1 || packet_id<=0 || packet_id>65535)
        return reject();
    const auto id=static_cast<std::uint16_t>(packet_id);
    for(std::size_t i=0;i<used_;++i)
        if(ids_[i]==id) return reject();
    ids_[used_++]=id;
    pending_=ticket;
    return true;
}
bool MqttConfirmation::confirm(std::uint64_t generation,int packet_id,
                               PublicationTicket& out) {
    out={};
    if(rejected_ || !pending_.ordinal || generation!=generation_ ||
       packet_id<=0 || packet_id>65535 ||
       ids_[used_-1]!=static_cast<std::uint16_t>(packet_id))
        return reject();
    out=pending_;
    pending_={};
    return true;
}
}
