#include "photo_multipart.hpp"
#include <cstdio>

namespace powerwatch::graphics {
namespace {
constexpr char boundary[]="PowerWatch-V5-Report-7f3a4c9e";
constexpr char marker[]="\r\n--PowerWatch-V5-Report-7f3a4c9e";
constexpr char footer[]="\r\n--PowerWatch-V5-Report-7f3a4c9e--\r\n";
constexpr std::int64_t max_id=4503599627370495LL;
struct Prefix {
    std::array<char,768> bytes{};
    std::size_t size=0;
};
Prefix prefix(std::int64_t chat,std::int64_t message) {
    Prefix out{};
    if (!chat || chat>max_id || chat < -max_id || message<0 || message>max_id) return out;
    const int n=message?std::snprintf(out.bytes.data(),out.bytes.size(),
        "--%s\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n%lld\r\n"
        "--%s\r\nContent-Disposition: form-data; name=\"message_id\"\r\n\r\n%lld\r\n"
        "--%s\r\nContent-Disposition: form-data; name=\"media\"\r\n\r\n"
        "{\"type\":\"photo\",\"media\":\"attach://photo\",\"caption\":\"Напруга\"}\r\n"
        "--%s\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"voltage.png\"\r\n"
        "Content-Type: image/png\r\n\r\n",
        boundary,static_cast<long long>(chat),boundary,static_cast<long long>(message),
        boundary,boundary):std::snprintf(out.bytes.data(),out.bytes.size(),
        "--%s\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n%lld\r\n"
        "--%s\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\nНапруга\r\n"
        "--%s\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"voltage.png\"\r\n"
        "Content-Type: image/png\r\n\r\n",
        boundary,static_cast<long long>(chat),boundary,boundary);
    if (n>0 && static_cast<std::size_t>(n)<out.bytes.size())
        out.size=static_cast<std::size_t>(n);
    return out;
}
struct Scan {
    std::size_t matched=0,bytes=0;
};
bool check_boundary(void* context,const std::uint8_t* bytes,std::size_t n) {
    auto& scan=*static_cast<Scan*>(context);
    if (n>report_png_size-scan.bytes) return false;
    scan.bytes+=n;
    // The marker's first CR does not recur within the marker.
    for (std::size_t i=0;i<n;++i) {
        const auto c=bytes[i];
        if (c==static_cast<std::uint8_t>(marker[scan.matched])) ++scan.matched;
        else scan.matched=c==static_cast<std::uint8_t>(marker[0])?1:0;
        if (scan.matched==sizeof(marker)-1) return false;
    }
    return true;
}
bool write_text(ByteSink sink,void* ctx,const char* data,std::size_t n) {
    return sink(ctx,reinterpret_cast<const std::uint8_t*>(data),n);
}
}
std::size_t photo_body_size(std::int64_t chat,std::int64_t message) {
    const auto head=prefix(chat,message);
    return head.size?head.size+report_png_size+sizeof(footer)-1:0;
}
bool stream_photo_body(std::int64_t chat,const VoltageReport& report,
                       ByteSink sink,void* context,std::int64_t message) {
    const auto head=prefix(chat,message);
    if (!head.size || !sink || !valid_voltage_report(report)) return false;
    // Snapshot the small immutable model, not the encoded image. Both
    // validation and emission use identical bytes, independent of the sink.
    std::array<VoltageSample,report_max_samples> samples{};
    std::array<std::uint32_t,report_max_samples> times{};
    for(std::size_t i=0;i<report.count;++i) {
        samples[i]=report.samples[i];
        if(report.elapsed_s) times[i]=report.elapsed_s[i];
    }
    auto snapshot=report;
    snapshot.samples=samples.data();
    if(report.elapsed_s) snapshot.elapsed_s=times.data();
    Scan scan{};
    if (!voltage_report_png(snapshot,check_boundary,&scan) ||
        scan.bytes!=report_png_size) return false;
    return write_text(sink,context,head.bytes.data(),head.size) &&
           voltage_report_png(snapshot,sink,context) &&
           write_text(sink,context,footer,sizeof(footer)-1);
}
}
