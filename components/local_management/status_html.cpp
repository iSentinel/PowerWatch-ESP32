#include "status_html.hpp"
#include <cstdio>

namespace powerwatch::management {
namespace {
constexpr std::string_view header=R"HTML(<!doctype html>
<html lang="uk"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>PowerWatch — стан пристрою</title>
<style>
:root{color-scheme:light dark;font:16px system-ui,sans-serif}
body{margin:0;background:Canvas;color:CanvasText}
main{max-width:780px;margin:auto;padding:20px}
h1{font-size:1.5rem}h2{font-size:1.05rem}
p{line-height:1.5}.muted{opacity:.75}
section{border:1px solid GrayText;border-radius:12px;padding:16px;margin:16px 0}
.phases{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
.phase{background:Field;border-radius:8px;padding:12px 6px;text-align:center}
.phase strong{display:block;font-size:1.3rem;margin:8px 0}
dl{display:grid;grid-template-columns:1fr auto;gap:10px;margin:0}
dt,dd{margin:0}dd{text-align:right;overflow-wrap:anywhere}
@media(max-width:340px){.phases{grid-template-columns:1fr}}
</style></head><body><main><header><h1>PowerWatch</h1>
<p class="muted">Стан пристрою · лише перегляд</p></header>
)HTML";
const char* supply(Supply s) {
    switch(s) {
    case Supply::pending:return "Уточнення стану";
    case Supply::present:return "Є світло";
    case Supply::partial:return "Не всі фази";
    case Supply::absent:return "Немає світла";
    default:return "Немає даних";
    }
}
const char* service(Service s) {
    switch(s) {
    case Service::disabled:return "Вимкнено";
    case Service::waiting:return "Очікування";
    case Service::running:return "Запущено";
    case Service::locked:return "Заблоковано";
    case Service::stopped:return "Зупинено";
    default:return "Немає даних";
    }
}
const char* forecast(const DeviceStatus& s) {
    if(s.forecast_mode==schedule::Mode::emergency) return "Екстрені відключення";
    if(s.forecast_mode!=schedule::Mode::scheduled) return "Немає даних";
    switch(s.forecast_slot) {
    case schedule::Slot::scheduled_on:return "За графіком є світло";
    case schedule::Slot::scheduled_off:return "За графіком немає світла";
    case schedule::Slot::possible_off:return "Можливе відключення";
    default:return "Невідомий інтервал";
    }
}
struct Writer {
    HtmlSink sink;
    void* context;
    bool put(std::string_view s) { return sink(context,s); }
    bool item(std::string_view name,std::string_view value) {
        return put("<dt>") && put(name) && put("</dt><dd>") &&
            put(value) && put("</dd>");
    }
    bool integer(std::string_view name,std::uint64_t n) {
        char text[32]{};
        const int size=std::snprintf(text,sizeof(text),"%llu",
            static_cast<unsigned long long>(n));
        return size>0 && static_cast<std::size_t>(size)<sizeof(text) &&
            item(name,text);
    }
};
bool phases(Writer& w,const DeviceStatus& s) {
    if(!w.put("<section><h2>Електропостачання</h2><p id=\"supply\">") ||
       !w.put(supply(s.network?s.supply:Supply::unknown)) ||
       !w.put("</p><div class=\"phases\">")) return false;
    for(unsigned i=0;i<3;++i) {
        const char label[]{'L',static_cast<char>('1'+i),0};
        const auto value=s.network?s.voltage[i]:no_voltage;
        char volts[8]="--";
        if(value<=4000) {
            const auto n=std::snprintf(volts,sizeof(volts),"%u.%u",
                static_cast<unsigned>(value/10),static_cast<unsigned>(value%10));
            if(n<0 || static_cast<std::size_t>(n)>=sizeof(volts)) return false;
        }
        if(!w.put("<div class=\"phase\">") || !w.put(label) ||
           !w.put("<strong>") || !w.put(volts) ||
           !w.put("</strong>В</div>")) return false;
    }
    return w.put("</div></section>");
}
bool resources(Writer& w,const ResourceSnapshot& r) {
    if(!w.put("<section><h2>Ресурси</h2>")) return false;
    if(!r.available || r.internal_min>r.internal_free ||
       r.internal_largest>r.internal_free)
        return w.put("<p>Немає даних</p></section>");
    return w.put("<dl>") && w.integer("Вільна внутрішня RAM, Б",r.internal_free) &&
        w.integer("Мінімум RAM, Б",r.internal_min) &&
        w.integer("Найбільший блок RAM, Б",r.internal_largest) &&
        w.integer("Вільна PSRAM, Б",r.psram_free) && w.put("</dl></section>");
}
}
bool status_html(const DeviceStatus& s,HtmlSink sink,void* context) {
    if(!sink) return false;
    Writer w{sink,context};
    return w.put(header) && phases(w,s) &&
        w.put("<section><h2>Сервіси</h2><dl>") &&
        w.item("Мережа",s.network?"Готова":"Недоступна") &&
        w.item("Telegram",service(s.telegram)) &&
        w.item("Healthchecks",service(s.healthchecks)) &&
        w.integer("Час роботи, с",s.uptime_ms/1000) &&
        w.put("</dl></section><section><h2>Графік відключень</h2><p id=\"forecast\">") &&
        w.put(forecast(s)) &&
        w.put("</p><p class=\"muted\">Прогноз, не вимірювання.</p></section>") &&
        resources(w,s.resources) &&
        w.put("<footer><p class=\"muted\">Знімок стану на момент формування. Оновіть сторінку для нових даних.</p></footer></main></body></html>");
}
}
