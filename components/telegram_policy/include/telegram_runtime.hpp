#pragma once
#include "bot_post_driver.hpp"
#include "delivery_nvs.hpp"
#include "telegram_profile.hpp"
#include "bot_preflight.hpp"
#include "bot_commands.hpp"
#include "channel_state.hpp"
#include "photo_multipart.hpp"
#include "voltage_csv.hpp"

namespace powerwatch {
// Why the bot does not work yet: the last request of the startup check.
struct StartupFailure {
    unsigned count=0;          // failed checks since the start, 0: none
    std::string_view method{};  // getMe checks the token, getChatMember the channel
    int status=0;              // HTTP status, 0: no answer
};
// Make the answers to the report commands. Called only when an admin asks.
struct ReportSources {
    // Text for a command from is_report, empty when nothing is known yet.
    // The second value is the word after the command.
    std::string_view (*text)(BotCommandKind,std::string_view)=nullptr;
    // nullptr when there is no data yet.
    const graphics::VoltageReport* (*chart)()=nullptr;
    // Table for /export, without a report when there is no data yet.
    VoltageCsv (*table)()=nullptr;
};
// Explicit synchronous step only. One caller and one exclusive NVS owner;
// do not run on the LCD task. No task creation or automatic activation.
class TelegramRuntime {
public:
    explicit TelegramRuntime(bool admitted) : admitted_(admitted),store_(admitted),chain_(store_) {}
    TelegramRuntime(const TelegramRuntime&)=delete;
    TelegramRuntime& operator=(const TelegramRuntime&)=delete;
    ~TelegramRuntime() {
        auto* bytes=static_cast<volatile char*>(token_.data());
        for (std::size_t i=0;i<token_.size();++i) bytes[i]=0;
    }
    // Load the exact durable scope before any network request. This
    // prepares the runtime; no delivery until ordered preflight succeeds.
    bool prepare_profile(const TelegramProfile& profile,std::uint64_t boot,
                         bool opt_in,std::uint64_t now) {
        if (!admitted_ || attempted_ || !opt_in || !boot ||
            !private_target(profile.meter()) || profile.chat()>=0 ||
            !profile.bot() || bot_token_id(profile.token())!=profile.bot()) return false;
        attempted_=true;
        if (!chain_.configure(profile.meter(),boot,profile.chat(),profile.bot(),
                              true,now)) return false;
        const auto token=profile.token();
        for (std::size_t i=0;i<token.size();++i) token_[i]=token[i];
        token_size_=token.size();
        bot_=profile.bot(); chat_=profile.chat(); prepared_=true;
        return true;
    }
    bool transport_cleanup_ok() const { return cleanup_ok_; }
    // True after Telegram has confirmed the token and the channel.
    bool verified() const { return verified_; }
    const StartupFailure& startup_failure() const { return startup_failure_; }
    // One step: the startup check first, then the channel message.
    ChainResult step(const VoltageProjection& projection,
                     LiveBotGate gate,void* context,const std::atomic_bool& cancel) {
        if (failed_) return ChainResult::locked;
        if (!prepared_) return ChainResult::idle;
        const std::string_view token{token_.data(),token_size_};
        BotPostDriver driver(token,gate,context,cancel);
        if (verified_) {
            const auto result=chain_.step(driver,projection,driver.now_ms());
            cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
            return result;
        }
        if (driver.now_ms()<startup_due_ || !chain_.preflight_ready(driver.now_ms()))
            return chain_.locked()?ChainResult::locked:ChainResult::cooldown;
        if (!driver.admitted()) return ChainResult::idle;
        return check_startup(gate,context,cancel);
    }
    // Answer at most one admin command. Runs only after the startup check
    // passed. A failed poll or reply is skipped and never stops channel posts.
    void poll_commands(const VoltageProjection& projection,LiveBotGate gate,void* context,
                       const std::atomic_bool& cancel,const TelegramAdmins& admins,
                       const ReportSources& reports={}) {
        if (!verified_ || failed_ || !admins.count) return;
        const Link link{gate,context,cancel};
        notify_admins(link,admins);
        BotUpdate update{};
        if (!fetch_update(gate,context,cancel,update)) return;
        const auto kind=classify_command(update,admins);
        if (kind==BotCommandKind::ignore) return;
        if (is_report(kind)) {
            const auto text=reports.text?reports.text(kind,command_argument(update)):std::string_view{};
            send_private(link,update.chat,text.empty()?"Даних ще немає":text);
            return;
        }
        if (kind==BotCommandKind::chart) {
            if (reports.chart) send_chart(link,update.chat,reports.chart());
            return;
        }
        if (kind==BotCommandKind::table) {
            if (reports.table) send_table(link,update.chat,reports.table());
            return;
        }
        if (kind==BotCommandKind::help) {
            BotRequest reply{};
            if (make_menu_reply(update.chat,help_text(),reply)) send(link,reply);
            return;
        }
        const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
        send_private(link,update.chat,answer(kind,update,projection,now));
    }
    // True when a message besides the power state may go to the channel now.
    bool can_post() const { return verified_ && !failed_ && !chain_.locked() && !waiting_for_admin(); }
    // Sends one such message. It is never repeated and never edited, and a
    // failure changes nothing for the message about the power state.
    bool post_once(std::string_view text,bool silent,LiveBotGate gate,void* context,
                   const std::atomic_bool& cancel) {
        BotRequest request{};
        return can_post() && make_text_message(chat_,text,request,silent) &&
               send({gate,context,cancel},request);
    }
    // True while a new channel message waits for the admin's /sent or /resend.
    bool waiting_for_admin() const { return chain_.waiting_for_admin(); }
private:
    // What a request needs besides the token. A driver sends one request
    // only, so every private message gets its own driver.
    struct Link {
        LiveBotGate gate;
        void* context;
        const std::atomic_bool& cancel;
    };
    std::string_view answer(BotCommandKind kind,const BotUpdate& update,
                            const VoltageProjection& projection,std::uint64_t now) {
        CreateCode code{};
        // While a create is open, /status repeats the question with its code.
        if (kind==BotCommandKind::status)
            return chain_.create_code(code)?unknown_create_text(code.data(),notice_)
                                           :status_text(projection);
        const bool posted=kind==BotCommandKind::sent;
        return resolve_answer_text(chain_.resolve_create(posted,command_argument(update),now));
    }
    // Ask the admins once per unknown create (each has its own code). In a
    // private chat the chat ID is the user ID. A failed notice is not
    // repeated; /status asks again.
    void notify_admins(const Link& link,const TelegramAdmins& admins) {
        CreateCode code{};
        if (!chain_.create_code(code) || code==notified_) return;
        notified_=code;
        const auto text=unknown_create_text(code.data(),notice_);
        for (std::size_t i=0;i<admins.count && !text.empty();++i)
            send_private(link,admins.ids[i],text);
    }
    void send_private(const Link& link,std::int64_t chat,std::string_view text) {
        BotRequest reply{};
        if (make_private_reply(chat,text,reply)) send(link,reply);
    }
    // True when Telegram accepted the request (BotRequest or BotUpload).
    template<class Request>
    bool send(const Link& link,const Request& request) {
        BotPostDriver driver({token_.data(),token_size_},link.gate,link.context,link.cancel);
        const auto reply=driver.post(request);
        cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
        return reply.authenticated_complete && reply.status==200;
    }
    // The image is drawn while it is sent, so it never has to fit in memory.
    void send_chart(const Link& link,std::int64_t chat,const graphics::VoltageReport* report) {
        if (!report) return send_private(link,chat,"Даних для графіка ще немає");
        struct Photo {
            std::int64_t chat;
            const graphics::VoltageReport& report;
        } const photo{chat,*report};
        const auto write=[](const void* source,BotSink sink,void* context) {
            const auto& p=*static_cast<const Photo*>(source);
            return graphics::stream_photo_body(p.chat,p.report,sink,context);
        };
        send(link,BotUpload{"sendPhoto",graphics::photo_content_type.data(),
                            graphics::photo_body_size(chat),write,&photo});
    }
    void send_table(const Link& link,std::int64_t chat,const VoltageCsv& csv) {
        const CsvMessage message{chat,csv};
        BotUpload upload{};
        if (make_csv_upload(message,upload)) send(link,upload);
        else send_private(link,chat,"Даних для таблиці ще немає");
    }
    // Ask Telegram for the next message when the poll interval has passed.
    bool fetch_update(LiveBotGate gate,void* context,const std::atomic_bool& cancel,
                      BotUpdate& update) {
        BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
        const auto now=driver.now_ms();
        BotRequest request{};
        if (!poller_.due(now) || !poller_.request(now,request)) return false;
        const bool got=poller_.accept(driver.post(request),update);
        cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
        return got;
    }
    ChainResult check_startup(LiveBotGate gate,void* context,
                              const std::atomic_bool& cancel) {
        std::uint64_t retry=0;
        auto exchange=[&](const BotRequest& request,auto verify) {
            BotPostDriver driver({token_.data(),token_size_},gate,context,cancel);
            const auto r=driver.post(request);
            cleanup_ok_=cleanup_ok_ && driver.cleanup_ok();
            retry=preflight_retry_after(r.body,r.status,r.authenticated_complete);
            startup_failure_.method=request.method;
            startup_failure_.status=r.status;
            return verify(r);
        };
        const bool passed=bot_preflight(exchange,chat_,bot_);
        if (cancel.load()) { failed_=true; return ChainResult::locked; }
        if (!passed || !gate(context)) return startup_failed(retry);
        verified_=true;
        return ChainResult::idle; // Delivery begins only on the next step.
    }
    // The startup check failed: wait and try again. A "too many requests"
    // pause is stored in NVS; any other failure waits 1, 5, then 30 minutes.
    ChainResult startup_failed(std::uint64_t retry_seconds) {
        ++startup_failure_.count;
        const auto now=static_cast<std::uint64_t>(esp_timer_get_time()/1000);
        if (retry_seconds) {
            if (chain_.preflight_rate_limit(retry_seconds,now)) return ChainResult::cooldown;
            failed_=true;
            return ChainResult::locked;
        }
        if (startup_failures_<3) ++startup_failures_;
        startup_due_=now+std::uint64_t{failure_pause(startup_failures_)}*1000;
        return ChainResult::cooldown;
    }
    std::uint64_t startup_due_=0;
    std::uint8_t startup_failures_=0;
    StartupFailure startup_failure_{};
    std::array<char,128> token_{};
    std::size_t token_size_=0;
    std::int64_t chat_=0;
    std::uint64_t bot_=0;
    CommandPoller poller_{};
    bool cleanup_ok_=true;
    AdminNotice notice_{};   // text of the question, kept while it is sent
    CreateCode notified_{};  // code of the open create the admins were asked about
    bool admitted_=false,attempted_=false,prepared_=false,verified_=false,failed_=false;
    DeliveryNvs store_;
    DeliveryChain<DeliveryNvs> chain_;
};
}
