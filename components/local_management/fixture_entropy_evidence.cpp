#include "fixture_entropy_evidence.hpp"
#include "soc/soc.h"
#include "soc/system_reg.h"
#include "soc/apb_saradc_reg.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/sens_reg.h"

namespace powerwatch::management {
namespace {
FixtureSourceSnapshot snapshot(bool peripheral) {
    FixtureSourceSnapshot s{};
    s.clock=REG_GET_BIT(SYSTEM_PERIP_CLK_EN0_REG,SYSTEM_APB_SARADC_CLK_EN)!=0;
    s.reset=REG_GET_BIT(SYSTEM_PERIP_RST_EN0_REG,SYSTEM_APB_SARADC_RST)!=0;
    s.digital=REG_GET_BIT(SENS_SAR_MEAS1_MUX_REG,SENS_SAR1_DIG_FORCE)!=0;
    s.clock8m=REG_GET_BIT(RTC_CNTL_CLK_CONF_REG,RTC_CNTL_DIG_CLK8M_EN)!=0;
    s.power=REG_GET_FIELD(SENS_SAR_POWER_XPD_SAR_REG,SENS_FORCE_XPD_SAR);
    if (peripheral && s.clock && !s.reset) {
        s.adc_read=true;
        s.timer=REG_GET_BIT(APB_SARADC_CTRL2_REG,APB_SARADC_TIMER_EN)!=0;
        s.gated=REG_GET_BIT(APB_SARADC_CTRL_REG,APB_SARADC_SAR_CLK_GATED)!=0;
    }
    return s;
}
bool isolated(const FixtureEntropyEvidence& e) {
    return e.lease && e.disarmed_profile && e.isolated && e.exclusive_adc && e.rf_disabled;
}
}
FixtureSourceState classify_fixture_source(const FixtureSourceSnapshot& a,
    const FixtureSourceSnapshot& b) {
    using State=FixtureSourceState;
    if (!(a==b)) return State::unknown;
    if (!a.clock && a.reset && !a.digital && !a.power && !a.adc_read)
        return State::inactive;
    if (a.clock && !a.reset && a.digital && a.clock8m && a.power==3 &&
        a.adc_read && a.timer && a.gated) return State::active;
    return State::unknown;
}
FixtureSourceState read_fixture_source_state() {
    const auto first=snapshot(true);
    const auto second=snapshot(true);
    return classify_fixture_source(first,second);
}
FixtureSourceState read_fixture_source_passive() {
    const auto first=snapshot(false);
    const auto second=snapshot(false);
    const auto state=classify_fixture_source(first,second);
    return state==FixtureSourceState::inactive?state:FixtureSourceState::unknown;
}
FixtureEntropyEvidence FixtureEntropyObserver::check(void* context) {
    if (!context) return {};
    auto& self=*static_cast<FixtureEntropyObserver*>(context);
    if (!self.external_) return {};
    auto before=self.external_(self.context_);
    if (!isolated(before)) return {};
    const auto state=read_fixture_source_state();
    auto after=self.external_(self.context_);
    if (!isolated(after) || before.lease!=after.lease ||
        state==FixtureSourceState::unknown) return {};
    after.source_verified=true;
    after.source_active=state==FixtureSourceState::active;
    return after;
}
}
