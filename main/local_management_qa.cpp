#include "sdkconfig.h"

#if defined(CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA) && CONFIG_POWERWATCH_LOCAL_MANAGEMENT_QA
#include "read_connection.hpp"
#include "management_workspace.hpp"
#include "mbedtls_reader.hpp"
#include "esp_log.h"
#include "mbedtls/ssl.h"
#include "mbedtls/version.h"
#include <cstring>

#if !defined(MBEDTLS_SSL_SRV_C) || !defined(MBEDTLS_SSL_KEEP_PEER_CERTIFICATE)
#error "Local management QA requires server TLS and retained peer certificates"
#endif

namespace {
using namespace powerwatch::management;
constexpr PeerEvidence synthetic{1,2,3,true,true,true,true};
struct OfflineDriver {
    bool received=false,closed=false;
    std::size_t sent=0;
    PeerEvidence current() const { return synthetic; }
    std::uint64_t now_ms() const { return 1000; }
    std::size_t read(char* out,std::size_t cap) {
        constexpr std::string_view req=
            "GET /api/v1/status HTTP/1.1\r\nHost: fixture.invalid\r\n\r\n";
        if(received || cap<req.size()) return 0;
        received=true;
        std::memcpy(out,req.data(),req.size());
        return req.size();
    }
    std::size_t write(std::string_view bytes) {
        if(closed || bytes.size()>512) return 0;
        sent+=bytes.size(); return bytes.size();
    }
    bool close() { closed=true; return true; }
};
// Static QA-only workspaces; no additional allocation on app_main stack.
static ManagementWorkspace workspace;

bool tls_config_probe() {
    mbedtls_ssl_config config;
    mbedtls_ssl_config_init(&config);
    const auto rc=mbedtls_ssl_config_defaults(&config,MBEDTLS_SSL_IS_SERVER,
        MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT);
    if(!rc) mbedtls_ssl_conf_authmode(&config,MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_config_free(&config);
    return rc==0;
}
bool offline_exchange() {
    OfflineDriver driver;
    DeviceStatus sample{};
    sample.uptime_ms=1000;
    if(!workspace.snapshots.publish(sample)) return false;
    ConnectionSlot::Lease lease(workspace.connection);
    return lease && lease.serve(driver,"fixture.invalid",workspace.snapshots) &&
        driver.closed && driver.sent>0;
}
}
extern "C" bool pw_management_qa() {
    ESP_LOGI("pw_management_qa",
        "mbedtls=%s request=%u response=%u snapshot=%u workspace=%u ssl_context=%u ssl_config=%u",
        MBEDTLS_VERSION_STRING,static_cast<unsigned>(sizeof(RequestFrame)),
        static_cast<unsigned>(sizeof(ReadResponse)),static_cast<unsigned>(sizeof(StatusSnapshot)),
        static_cast<unsigned>(sizeof(ManagementWorkspace)),static_cast<unsigned>(sizeof(mbedtls_ssl_context)),
        static_cast<unsigned>(sizeof(mbedtls_ssl_config)));
    // Denied-path link smoke only. No real certificate or handshake.
    powerwatch::QualifiedTime clock({});
    const auto denied=mbedtls_reader(nullptr,{}, {},clock,{});
    return !denied.reader_role && tls_config_probe() && offline_exchange();
}
#endif
