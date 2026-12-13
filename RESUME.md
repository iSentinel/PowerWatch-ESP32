# Resume

Current baseline: 0.1.0-dev, foundation. Start with the exact Git HEAD and CI status.
Host tests: `python3 tools/test.py`.
Firmware build: ESP-IDF v5.5.6, esp32s3, 16 MiB flash, quad PSRAM.
Foundation target compile PASS at 6d667ea. LCD diagnostic build 7299248 passed; exact downloaded artifact verified. SD/NVS and artifact verifier CI and independent downloaded artifacts PASS at a639d4a and a962de3; pure Wi-Fi policy host-tested. Next: qualify STA/DHCP/reconnect on actual hardware, implement authenticated onboarding. Fresh firmware does not start radio; existing settings require explicit opt-in. SD metadata and NVS schema probes implemented without auto-format or auto-erase.
Do not flash, publish a release, enable external heartbeats, or touch the existing server without the applicable acceptance step.

Current work: STA adapter compile and independent downloaded artifact PASS (3114956); host-only integration scheduler and HTTPS policy implemented/tested. No provisioning writer or actual external network transport yet. Continue with CI evidence, authenticated local onboarding, then ESP HTTPS adapter and mock integration tests.

New work: versioned Wi-Fi profile and private offline generator implemented; SDK synthetic fixture and HTTPS GET adapter CI pending. No physical provisioning, on-device authenticated writer or active external services.

833cae9 target build and independent artifact verification PASS. Heartbeat endpoint, power mode, throttle and Healthchecks reply policies host-tested; not wired to live dispatch. Next: qualify SDK fixture and HTTPS build, then real local transport fixture, actual scheduler integration, authenticated provisioning and hardware acceptance.

Latest: host dispatch controller PASS; SNTP/clock policy and offline linked target smoke implemented. All external services remain disabled; no hardware flash or authenticated time source. Verify current target CI and image sizes, then local fixture transport integration and physical acceptance.

Dispatch/HTTPS bridge host mock QA PASS. SvitloBot remains hard-blocked at transport boundary until response qualification. Next: target CI, isolated real TLS, authenticated time/configuration and hardware runtime ownership.

Loopback TLS fixture host qualification PASS; ESP32-side fixture trust and actual transport owner remain open. No external endpoint requests.

Linked HTTPS/clock target CI and independent artifact PASS at 672d4d0; app 1058176 bytes. Evidence: docs/evidence/linked-https-ci.md. Current next: runtime transport ownership and isolated device TLS tests, SvitloBot response contract, ICMP/Ping and physical onboarding. No active heartbeat.

Exclusive worker mailbox (9499721) and supervisor host QA PASS; no real worker startup. Continue target CI, periodic readiness and config, hardware TLS and ping.

Ping reachability policy host QA PASS; ICMP transport not implemented. Three consecutive replies/timeouts required, local errors and lost network invalidate state; no inference about mains. Continue with target CI and ICMP adapter.

Ping freshness gap and local-error transition regressions fixed; 36 assertions pass. Worker and supervisor code committed; check latest target CI before physical use.

9499721 worker target CI and exact artifact PASS, 1059216 bytes; docs/evidence/worker-ci.md. Supervisor and Ping target CI pending at observation. Next: periodic readiness/configuration, ICMP adapter, real isolated hardware TLS. No live integrations.

628fc5d and previous five target CI PASS. STA readiness publication implemented, host freshness tests pass; target CI pending. It is a local association/IP gate, not proof of Internet access. No live integrations.

Private IPv4 ICMP packet policy and single-probe raw socket adapter added, boot admission closed. Target CI and actual hardware probe/cadence remain open. SDK esp_ping receive/send error semantics reviewed.

Same-subnet ICMP admission implemented: fresh STA IP and netmask, private unicast only, no broadcast/self/off-subnet targets. Host QA PASS; target CI pending.

Ping cadence/ownership policy implemented and host-tested; f942e08 STA readiness target CI PASS. Next: confirm ICMP/subnet target CI, periodic ping worker wiring, device QA, Shelly read-only RPC. All integrations still inactive.

Verified f942e08 firmware artifact: 1060912 bytes; see docs/evidence/network-readiness-ci.md. ICMP, subnet and cadence changes host-tested; verify target CI and wire a periodic single-owner worker next. No live network probes.

All six previous CI passed at c2a3184. Ping Worker and expiring snapshot implemented, host QA PASS; target CI and hardware acceptance pending. No actual packets sent.

Shelly EM.GetStatus decoder implemented, actual pinned SDK cJSON host fixture PASS; target CI pending. Boot uses only a synthetic response. No Shelly RPC traffic. Next: read-only transport and outage debounce.

Outage transition/baseline policy host QA PASS; no fabricated transition after lost observation continuity. Next: validated Shelly GET transport and measurement ownership, hardware tests, persistence.

Initial fixed read-only Shelly GET transport implemented and tested with mocked SDK and actual cJSON. No auth or polling activation, no live traffic. Check target CI; next digest auth/identity, observation owner, then SD history.

Ping Worker and Shelly decoder target CI/independent artifact PASS (7bf2f64, 2043cd5); latest verified app 1073872 bytes. Evidence: docs/evidence/ping-shelly-ci.md. Shelly transport host/mock QA PASS, target CI pending at observation. Next: verify CI, authenticated RPC and periodic ownership, then observation history. No physical boot or live network requests.

SHA-256 Digest challenge/response and fixed transport wiring host/mock QA PASS. Target CI and real Shelly authentication remain open. Next periodic measurement ownership, state snapshots and SD history.

Periodic Shelly worker/measurement runtime host QA PASS; target CI pending. Worker needs explicit admission and Digest configuration, no live activation or event journal. Next: verify target build, event persistence/SD history, configuration and physical meter QA.

Digest transport target CI and exact artifact PASS at 7ddcde0; docs/evidence/shelly-digest-ci.md. Worker target CI pending at observation. History codec remains unimplemented after blocked tool execution; repository clean before evidence commit. Next: qualify worker, then history format and journal, hardware acceptance and configuration. No live activation.

dd53b20 worker target CI and independent artifact PASS. Volatile supply-event publication added and host-tested, including loss of admission and expired samples. History implementation remains open; previous blocked history write was not retried.

Three-phase display model host QA: valid zero is numeric, invalid/stale is --.- V, contradictory raw/confirmed state is pending. No LCD rendering or automatic monitor mode yet. Previous MicroSD blocker remains open.

LCD monitor stripe renderer host QA PASS; existing boot color pattern unchanged. Explicit rendering API added, no automatic invocation. Physical orientation, colors, refresh behavior and Ukrainian localization open.

Evidence docs/evidence/measurement-monitor-ci.md: worker artifact independently verified, 0c1791a target CI PASS. Monitor model and stripe renderer host QA PASS, target CI pending at observation. Continue target verification, LCD mode qualification and remaining independent integration tasks. Prior history tool blocker unresolved; no SD writes or automatic network activation.

Target CI 46438413268 failed on format-truncation; fixed bounded voltage formatter and added 400 V and rounding-boundary regressions. Recheck corrected target CI before LCD qualification.

f0ea75c corrected target CI and artifact independently verified. Button-controlled monitor/diagnostic mode and refresh policy implemented; physical board not touched. Prior MicroSD tool blocker remains open.

Initial Ukrainian LCD labels and original Cyrillic bitmap glyphs implemented; host raster checks cover visible glyphs in all five states. Target CI and visual hardware acceptance pending.

456da8a and 7d82984 target CI PASS; exact 456da8a artifact verified, app 1086896 bytes. LCD-M01..M10 acceptance matrix published, physical acceptance pending. No new SD history or live integrations.

Main-loop resource diagnostics added: internal/PSRAM heap, main task stack watermark, 60 s cadence and debug-only render duration. Host QA PASS; target CI and hardware measurements pending.

Started independent 0.4.0 host message intent policy while SD history and physical acceptance remain blocked/open. No Telegram API, persistence, automatic delivery, token or production changes.

234cfe4 target CI and independent artifact PASS, app 1087360 bytes. Telegram delivery transaction model host QA added: explicit initialization, chat/boot scope, pending attempt, settle/reconcile. No actual persistence or API traffic.

13703bf and previous four CI PASS. Telegram 429 retry gate implemented and host-tested; no persistent cooldown or API activation.

Delivery record v1 host QA PASS: 64-byte codec, CRC and schema/pending checks. No NVS write or device storage activation. Next: atomic persistence owner and persistent retry semantics.

All five prior CI PASS at e42f659. Bot API reply decoder host QA with pinned cJSON PASS; target compile and actual transport pending. No live API calls.

Delivery owner host QA PASS; simulated commit/readback before send, pending recovery and failed writes lock. Actual NVS, persistent 429 and runtime wiring open.

NVS delivery adapter with mocked SDK and owner QA PASS; disabled boot smoke links decoder/adapter. Target CI pending; no device writes. Next persistent cooldown and physical NVS acceptance.

Decoder CI and exact artifact verified at 0c19439; see docs/evidence/telegram-delivery-ci.md. NVS adapter and delivery owner host QA PASS. Latest target CI pending at observation. Persistent cooldown and reconciliation remain open. No physical writes or live messages.

8ef8a73 target CI PASS. Persistent cooldown v2 and atomic verified 429 settlement host QA PASS; no migration, no live storage. Boot-scope reconciliation and physical power-loss qualification remain open.

Owner requested Shelly reachability as a power signal. Added opt-in separate suspected-outage policy and dedicated Healthchecks signal mapping, host QA. Dual-target probing, topology configuration and hardware validation open. No live traffic.

Paired ICMP policy/worker implemented and host-tested. One owner, two distinct targets, sequential probes, contrary-sample invalidation. No live probing. Next bind target identity and topology to health dispatch; target CI and physical acceptance pending.

Hybrid evidence/configuration and dedicated power-check settings bridge host QA PASS. RPC target binding and single-owner startup reservation added. No automatic dispatch, stored topology or physical activation. aa8c5af and 3c0b224 target CI PASS.

Hybrid profile codec and read-only NVS adapter host/mock QA PASS. cd9a6c2 target CI PASS. No live profile provisioned or read; boot only tests denied admission. Next periodic supervisor and private provisioning.

1a717a7 target CI PASS. Hybrid supervisor and explicit target step bridge host QA PASS; no automatic task or network activation. Requires exclusive transport owner, trusted time and private provisioning. Next verify CI, qualify linked artifact, and implement offline provision/diagnostics.

Hybrid binding 1a717a7 independent target artifact PASS; see docs/evidence/hybrid-monitor-ci.md. Profile and supervisor host QA PASS; check latest target CI before qualification. No live activation.

54df8e4 target CI PASS. Combined private Wi-Fi/Hybrid NVS generator host QA and cross-language fixture PASS; SDK fixture expanded, target CI pending. No live secrets or flash. Shelly credentials and activation still separate.

52d0873 and a3f17b4 target CI PASS. Hybrid LCD projection/amber suspected outage glyphs host QA PASS; no activation, physical test pending. Next verify latest CI and wire admitted task lifecycle.

52d0873 supervisor firmware independently verified, evidence updated. f8525d4 private offline provisioning and 4b9fe95 hybrid LCD host QA PASS. Next: configured worker lifecycle and separate Shelly credentials; check target CI.

9d25b1a and prior five CI PASS. Shelly Digest profile codec, read-only NVS and combined private image support; host QA. No real secrets or NVS access. Next explicit local worker admission and main UI binding. Remove only own disposable scratch files; preserve QA evidence, backups and private data.

Local Hybrid lifecycle and explicit CONFIG_POWERWATCH_LOCAL_HYBRID (default n) main-loop/LCD wiring host QA PASS. Partial startup locks lifecycle; an already-started worker may continue until reboot. External services remain disabled. Target CI and physical qualification pending.

cbaf174 SDK and target CI PASS; independent firmware verification recorded. Added compile-only opt-in CI and default-off assertion, plus failed provision-directory cleanup. CI pending. Verification scratch removed after evidence; preserve tracked files, historical QA, backup and private data.

cb9e120: host, firmware, opt-in local compile PASS. External power-check lifecycle and target step adapter host QA; requires local-running, network, independently trusted time and transport qualification gates. Boot smoke remains disabled. No live startup.

HTTPS worker now rechecks STA/clock at dequeue; HYB-01..09 and HC-01..07 acceptance matrix added. External time trust, physical qualification and periodic caller remain open.

Dual-configuration cb9e120 CI independently confirmed; default artifact verified, temporary copy removed after evidence. External lifecycle and dequeue gate commits published. Next: external trusted time/TLS qualification and independent Telegram request preparation. Preserve historical QA evidence; remove own scratch.

31768e2 target CI PASS. Telegram bounded text request encoder host QA, numeric chat/message ID and strict UTF-8. No token, HTTP call, or device activation. Next link request and response to mock transport, then physical qualification.

b5e2136 and 05f24ec target CI PASS. Ukrainian voltage text projection joins fresh bound measurement, latest event metadata and request planning in host QA. No text for partial/absent/unknown; no fabricated inferred zero. Transport, durable history/reconciliation and hardware open.

05f24ec diagnostic artifact independently verified; scratch removed. Telegram request/text increments b314b04 and 8f14662 published, host QA PASS. Next: exclusive mock delivery chain and HTTPS POST transport; hardware time/TLS and durable event recovery remain open.

Telegram delivery chain host QA: fresh projection -> pending commit -> mock POST -> cJSON reply -> durable settlement; same-event identical accepted text suppressed in RAM. Failed/uncertain attempts latch; no actual transport or reboot reconciliation.

8f14662/5849cf4 CI PASS. Manual Telegram HTTPS POST adapter and mock QA, fixed endpoint, CA bundle, no application retries, exact bounded Content-Length. Chunked responses unsupported; target CI, runtime wiring, SDK log redaction and physical TLS/deadline qualification pending.

8f14662 diagnostic artifact verified, scratch removed. ba5f8bc mock delivery chain and 628c011 manual POST adapter published, both host suites PASS. Next: verify target CI, bind POST adapter to exclusive driver with live admission and private configuration; chunked response support and boot reconciliation remain open.

628c011 and d1055aa CI PASS. Explicit chunked response framing and bounded decoded drain mock QA; actual SDK parser/TLS on board remains unqualified. No external calls.

TelegramRuntime explicit synchronous step wired to NVS owner and BotPostDriver; one attempt per driver, admission rechecked around allocation/POST, heap buffer wiped on destruction. No task, automatic startup, token profile or independently qualified live gate. Host QA and disabled linked smoke; target CI pending.

628c011 diagnostic artifact verified; scratch removed. 6080a78 explicit chunked response and 8a5b9d8 admitted POST runtime bridge published; host QA PASS. Next qualify target CI, bot identity and private configuration, explicit boot reconciliation and dedicated task ownership. No live traffic.

6080a78/8a5b9d8/7ef5558 all CI PASS. Delivery record v3 adds bot ID (72 bytes), same NVS key, older records rejected. Runtime token fixed at configure and wiped on destruction. Scope mismatch locks before POST; token prefix is not independently verified getMe identity. Host QA, target CI pending.

Telegram profile v1 (160 bytes), IP/chat/bot binding, read-only NVS and combined private generator --telegram. Python/C++ synthetic fixture and 160 corruption cases host QA. No delivery initialization or live tokens. SDK CI pending; next explicit recovery policy.

Boot rebind proposal host QA: exact reviewed record, explicit approval, new boot, unchanged bot/chat, no pending or rate latch; reset only boot-local acknowledged sequence, preserve cooldown/identity/attempt. Pure planner, no storage application or live approval. Meter IP is profile-bound, not encoded in delivery record; profile changes require separate review.

8a5b9d8 diagnostic artifact verified; scratch removed. Bot scope v3, private profile and reviewed boot rebind proposal published; host QA PASS. Next check CI, implement exclusive reviewed commit/readback and fresh-state initialization policy, then worker lifecycle. No actual rebind or live traffic.

72c195a and 4fd6e6e CI PASS. Reviewed boot rebind NVS maintenance operation now checks exact bytes, commits and reads back, retires the maintenance instance. Mock fault QA only; no actual approval or device write. Exclusive ownership is a caller obligation. Next fresh initialization policy.

c4d3063/e7b4f1e target CI PASS. Fresh-device initialization API requires external approval and fresh-device attestation, existing namespace, exact NVS_NOT_FOUND twice, commit/readback; refuses existing corrupt/legacy records. Mock QA, no actual initialization. Next worker admission and verified bot identity.

getMe identity response verifier added using bounded SDK cJSON parser, strict canonical integer lexemes, expected bot ID and is_bot. Synthetic host QA only, no getMe transport or channel permission verification. Bot API 10.5 BotFullInfo retains required identity fields.

4fd6e6e diagnostic artifact independently verified; scratch removed. bc41c83 reviewed rebind, d5e8eb4 fresh init and 4758835 getMe verifier published with host QA. Next check CI, implement read-only identity/permissions transport and exclusive worker admission; physical maintenance requires separate approval.

7d63944 and preceding five CI PASS. Read-only identity/member requests and strict channel permission decoder host QA. No live API calls or permission changes. Next bind both responses to a one-shot admission exchange.

Ordered read-only bot preflight now mandatory for explicit TelegramRuntime configure_profile, same token, one attempt per runtime, live gate checked around requests, no delivery configuration on failed identity/rights. Mock SDK and cJSON host QA; no live requests. Rights snapshot only, no periodic requalification or durable preflight cooldown; no automatic startup.

7d63944 diagnostic artifact verified, scratch removed. ce1fa7b and 5c12f0e read-only channel rights and mandatory ordered preflight published, host QA PASS. Next verify target CI and design exclusive Telegram worker/admission lifecycle; preflight cooldown and live qualification remain open. No real API calls.

72dcab5 and preflight CI PASS. Dedicated Telegram worker with one boot-lifetime reservation, caller-qualified live gate, 12 KiB provisional stack and 250 ms cadence. Host lifecycle QA and denied linked smoke; target CI pending. No automatic invocation, external gate or maintenance coordination implemented. Stop is cooperative; SDK calls may block.

Telegram startup now loads durable scope first, waits full persisted cooldown, then checks identity/rights before delivery. Authenticated preflight 429 updates existing cooldown/rate budget without changing attempt or message identity; current worker locks. Host owner/cJSON QA, target CI pending. No automatic live startup or rebind; a failed cooldown write still needs operator reconciliation.

72dcab5 diagnostic artifact verified, scratch removed. df066d5 dedicated worker and 8e9b4a6 durable preflight cooldown published. Both host suites PASS; check target CI next. Worker automatic activation is not wired. Next exclusive maintenance/transport coordination and full runtime mock integration, then independent graphics QA. Physical MicroSD history remains blocked from prior operation; do not retry that blocked operation.

DeliveryNvs now acquires an atomic exclusive instance lease on first admitted operation and holds it through destruction, including locked maintenance instances. Contending instances fail before SDK access. Same-instance serialization and other direct SDK writers remain caller obligations. Host QA; target CI pending.

8e9b4a6 and 5918e8b target CI PASS. Actual TelegramRuntime/NVS/POST adapters now exercised together against mocked SDK and pinned cJSON: cooldown, ordered preflight, committed pending, dedup, 429 and failures. No real requests or physical NVS. Next coordinate outbound transport workers and qualify graphics independently.

5918e8b artifact verified; scratch removed. 15de835 exclusive storage and 15f5a97 full runtime mock QA published. Next check target CI and coordinate outbound transport ownership, then graphics. No live activation. Preserve historical QA evidence and backups; remove own scratch.

15de835/15f5a97/c69c64f target CI PASS. Shared outbound HTTPS worker lease acquired before Telegram step (before pending write) or generic GET; contention yields idle/transient failure respectively. Failed SDK cleanup latches both worker paths. Generic task creation atomically reserved. Host QA, target CI pending; no live startup.

0.5.0 independent graphics started: four-bit palette streaming PNG encoder, max 800x600, one index row and one stored DEFLATE block, no full-frame allocation. Host exact-pixel and sink-failure QA, target component compile pending. No SD writes, history, media delivery or final report design.

c69c64f diagnostic artifact independently verified; scratch removed. 014973b shared outbound arbitration and b345212 indexed PNG foundation published with host QA. Next check target CI, implement provisional V5 layout and Ukrainian glyphs using synthetic data; history/SD operation remains blocked from earlier tool refusal and is not retried. No live activation.

014973b/b345212/8cc9ba5 all target CI PASS. Provisional V5 report layout 720x480, restricted Ukrainian glyphs and bounded immutable 2..120 sample model; missing values break traces, 0/400 V valid. Golden-pixel fixture and all-missing row QA. No real timestamps, history, SD writes, media or hardware acceptance.

V5 exact stream length implemented, fixed report 181551 bytes, odd-width and maximum dimensions verified; diagnostic target links the denied report path, no output sink or actual report during boot. Target CI pending. Next immutable timestamp-aware report input and media planning; no SD access.

8cc9ba5 artifact verified, scratch removed. c95fec4 provisional V5 report and 5e442d7 exact stream length/denied linked smoke published. Host graphics tests PASS, full host regression at c95fec4 PASS. Next confirm CI, timestamp-aware immutable report model and media planning, final design review. Earlier blocked SD operation not retried. No live activation.

6d38ae8 and prior graphics CI PASS. Optional elapsed-seconds report axis, strictly increasing offsets, 7-day bound, explicit maximum gap and same-column rendering. Both golden fixtures PASS. No absolute time, persistent history or SD access.

Offline sendPhoto body stream: fixed caption, negative numeric chat, exact length, bounded model snapshot and pre-emission boundary scan. Host MIME/PNG verification; no transport or delivery authorization. Next media transaction mode/edit planning and target CI.

6d38ae8 diagnostic artifact independently verified; scratch removed. bfb45c5 timed axis full host QA and bafc086 offline multipart fixture PASS. Next verify CI, design media create/edit transaction binding and immutable input qualification; no actual sendPhoto or editMessageMedia. Earlier blocked SD operation not retried.

9c1c6ec and preceding graphics CI PASS. Offline editMessageMedia body supports positive message ID, InputMediaPhoto attach://photo and exact stream size. Independent MIME/PNG fixture; no real media transport.

Delivery record v4 uses byte 7 for text/photo kind (72 bytes unchanged), rejects v3 without migration. Text chain rejects photo scope before network. Offline media request binds exact pending record bytes and validates method/size; no media runtime, photo initialization, actual POST or delivery authority. Host QA.

9c1c6ec diagnostic artifact independently verified; scratch removed. 68525be media edit and 6e6b0a2 typed v4 delivery/offline media binding published; full host/cJSON QA PASS. Next verify target CI, implement media response type verification and exclusive mock delivery owner with report freshness before streaming transport. No automatic migration, photo initialization or live traffic. Earlier blocked SD operation not retried.

dd66672 and preceding media CI PASS. Photo response decoder requires nonempty bounded PhotoSize array and exact IDs; text mode rejects photo. Delivery response numbers now canonical integers; contradictory success fields rejected. Host cJSON QA; no real API.

Independent MediaChain template uses DeliveryOwner photo scope, fresh present projection and bound timed report matching latest observed timestamp/voltage and event, copies bounded immutable model before pending commit; exact model dedup in RAM, absence acknowledgement and create/edit/rotation, mock post and pinned cJSON. No active worker, actual history, preflight integration or HTTPS media transport.

dd66672 diagnostic artifact independently verified; scratch removed. 6bd5311 photo reply and 0620c7b independent MediaChain mock QA published. Next verify target CI, bounded streamed HTTPS media transport and actual runtime admission; no automatic photo activation. Earlier blocked SD operation not retried.

11d47d9, 0620c7b and 6bd5311 CI PASS. Media HTTPS edit blocked by tool; no changes and no retry. MicroSD earlier operation remains blocked. Independent 0.6.0 schedule model: bounded UTC intervals, exact source/location binding, emergency/unknown separation, 15-minute freshness, trusted clock contract. No provider API or actual address. Host QA, target CI pending.

ScheduleCache adds single-source/location replacement, publication rollback rejection, same-revision conflict suppression until newer publication, receipt refresh only on qualified identical response, monotonic rollback latch. RAM only, no authenticated provider adapter. Host fixture QA; next verify CI and qualify source formats/timezone.

Both schedule commits failed target CMake configuration (runs 46580227897 and 46580343852): network_policy is header-only, not an ESP-IDF registered component. Fix uses the existing private include-directory convention. Target CI must be rechecked.

cb6ae9e fixes target CMake dependency. Added bounded Europe/Kyiv conversion for 2026-2027 only; explicit offset resolves fall fold, nonexistent spring times reject. Independent system zoneinfo oracle. Provider public web pages checked; no stable documented machine contract established, no live provider adapter. Target CI pending.

6294843 civil-time oracle PASS (17925 cases). Added local schedule intermediate normalization with complete dates and explicit fold offsets, 23/25-hour day and overlap fixtures. No actual provider format or network. Next verify target CI and independent schedule display projection. Media HTTPS and MicroSD blocked operations not retried.

cb6ae9e/6294843/9ba0c27 target CI PASS. UTC-to-Kyiv inverse and Ukrainian display projection use qualified cache only; explicit end date/time/offset, no countdown for unknown or emergency. No actual LCD binding. Host fixtures; target CI pending.

aec4e31 schedule display/UTC inverse published. Added rolling 24 elapsed-hour timeline (48 half-hour buckets), requires complete known coverage for color, mixed known states explicit, no extrapolation. Cache publication age now checked during projection, not just receipt. Full host QA; target CI pending. No actual provider or display activation.

9ba0c27 diagnostic artifact independently verified, scratch removed. aec4e31 and 05f85df published with host PASS. Next verify CI, independent LCD schedule raster and golden-pixel fixtures; actual provider activation remains unqualified. Earlier blocked operations not retried.

e49e527, aec4e31 and 05f85df target CI PASS. Independent schedule raster shares monitor band primitives/glyphs, 135x240, 48 cells in 4 rows, relative elapsed labels, explicit local interval end. Three synthetic RGB565 goldens, guards and glyph coverage. Full host regression. No real LCD switch/provider integration.

926adf6 raster published after glyph coverage caught missing Cyrillic Х; fixed and all goldens/full host PASS. Shared LCD DMA path and default-off POWERWATCH_SCHEDULE_PREVIEW: diagnostic long-press third page unavailable-only, default pattern/voltage unchanged. CI compiles opt-in variant; no provider, clock or storage activation. Hardware visual acceptance pending.

e49e527 artifact verified; scratch removed. 926adf6 raster and 5abe623 diagnostic page published. Next confirm CI, independent forecast report rendering and qualify provider contract; actual source activation requires trusted time and source qualification. Blocked Media HTTPS/MicroSD operations not retried.

926adf6/5abe623/280da91 target CI PASS. Separate schedule PNG 720x320, 121071 bytes, cache/clock snapshot, Kyiv start-of-forecast and known interval end, 48 relative half-hour cells, explicit forecast-only label. Missing Й glyph fixed before golden hashes. Full host QA; target CI pending. No delivery, live provider or SD.

690de15 forecast PNG published/full host PASS. Community ha-yasno-outages format research: distinct planned/probable, minute slots, date and publication; official contract not confirmed. Offline typed YASNO day normalizer only: exact scope, no extrapolation, waiting rejected, emergency suppresses slots, planned DST days rejected until semantics qualified. Host fixture PASS. No live provider or JSON parser.

280da91 diagnostic artifact independently verified; scratch removed. 690de15 forecast PNG and 182420c offline typed YASNO day published. Next confirm target CI, qualify documented provider data and typed day/cache update contract (including multiple days and explicit invalidation), then local management. Blocked media HTTPS and MicroSD operations not retried.

c98c53e/182420c/690de15 target CI PASS. Added coherent YASNO 1–3-day batch and cache integration, contiguous dates and same publication, emergency only single current day, no partial output, failed update invalidates with monotonic admission. Host fixture; independent per-day revisions and actual source still unqualified.

0451192 batch published/host PASS. Added 24-byte PWES v1 schedule profile and five explicit admission gates, no persistence or provider startup. Refresh 60..600 seconds preliminary, canonical disabled. Full host regression; target CI pending. Next source contract qualification or independent read-only local management projection.

c98c53e diagnostic artifact independently verified; scratch removed. 0451192 coherent YASNO batch and b26e368 default-disabled source profile published. Full host regression PASS. Next verify target CI; independent local-management read-only status projection while provider contracts are unresolved. Blocked media HTTPS and MicroSD operations not retried.

5f3a699/b26e368/0451192 target CI PASS. Started independent 0.7.0 local management: typed diagnostic projection, bound fresh measurement, explicit unavailable sentinel, separate forecast, expiring service/resource snapshots. No credentials or raw config in output; no actual server or worker wiring. Host QA.

0a4ad76 typed projection published. Added offline status JSON schema 1 with 768-byte caller buffer, numeric voltages/null, fixed enum labels, separate forecast/resources, no arbitrary strings. Independent parser and capacity QA. Full host regression; target CI pending. No HTTP listener or authentication.

5f3a699 diagnostic artifact independently verified; scratch removed. 0a4ad76 typed status and c9582f1 offline JSON published; full host QA PASS. Next verify target CI, static Ukrainian dashboard and read-only route policy with explicit authentication boundary. No live listener until qualified. Blocked Media HTTPS/MicroSD operations not retried.

0841e0c/0a4ad76/c9582f1 target CI PASS. Offline Ukrainian HTML dashboard uses fixed labels, numeric values, streaming sink, no JavaScript or external resources. Host HTML parser/bounds checks; no browser visual QA or live listener.

d143fd2 offline Ukrainian HTML published. Added pure read_route/read_body for exact GET / and /api/v1/status, all four external admission gates, no listener/auth implementation or write handlers. Host route matrix and full regression; target CI pending.

0841e0c diagnostic artifact independently verified; scratch removed. d143fd2 offline HTML and 8ee867f read-route policy published; full host QA PASS. Next confirm target CI, bounded local management snapshot ownership and secure response framing design; live listener and actual authentication remain unqualified. No prior blocked operation retried.

b6f4f1c/d143fd2/8ee867f CI PASS. Added nonblocking StatusSnapshot single-publisher/multiple-reader copy with 1s capture TTL, explicit invalidation, rollback latch and concurrent host QA. No worker/server wiring.

fd97382 snapshot handoff published. Offline ReadResponse uses caller-owned 4096-byte body/768-byte header buffers, exact Content-Length, no-store/CSP and empty error responses; unauthenticated 401 plan maps to 403 until auth scheme qualified. Fresh snapshot required, otherwise 503. Full host QA pending target CI. No listener/auth/actual network.

b6f4f1c diagnostic artifact independently verified; scratch removed. fd97382 snapshot handoff and d5509df offline HTTP framing published, full host PASS. Next verify target CI and define authentication/session and local TLS qualification contract. No live listener or automatic startup; prior blocked Media HTTPS/MicroSD operations not retried.

4c56db3/d5509df/fd97382 target CI PASS. Initial local management TLS qualification candidate: mutually authenticated TLS and explicit reader role. ReadSession is pure one-request lifecycle, verifies supplied connection/principal/policy revision, five-second lifetime and revalidation, closes on mismatch/revocation/rollback. Host fixture; no actual certificate verification, listener or credential provisioning.

48f19db authorization lifecycle published/host PASS. Read exchange template connects session claim to snapshot response, sends at most 512 bytes per mock write, revalidates peer/time before and after each write, 250ms successful-response budget from capture, no replay, resets workspace. Host regression; no network or TLS adapter.

4c56db3 diagnostic artifact independently verified; scratch removed. 48f19db session and 94ef926 mock exchange published, full host PASS. Next verify target CI and qualify mTLS peer evidence with isolated synthetic certificates/loopback or offline tests, plus exact bounded HTTP request parsing. No actual listener or production activation; earlier blocked Media HTTPS/MicroSD operations not retried.

59ab267/94ef926/48f19db target CI PASS. Added offline complete-frame parser for exact GET / and /api/v1/status, 4096-byte cap, 32 unique headers, exact configured Host, no body/pipeline/ambiguous framing. Host fixture; no actual read or listener.

30f51ae parser published/host PASS. Isolated Python/OpenSSL MemoryBIO host mTLS fixture: disposable CA/leaf keys, verified client and server, role by exact leaf fingerprint, missing/untrusted/wrong usage/hostname rejected. No sockets or persistent credentials. Host-only; ESP-IDF TLS adapter and revocation/provisioning remain open.

59ab267 diagnostic artifact independently verified; scratch removed. 30f51ae exact request parser and 84a892e MemoryBIO host mTLS tests published, full host PASS. Next verify target CI, connect parsed requests to offline exchange with explicit request accumulation/closure contract, qualify target TLS evidence and resource bounds. No live listener. Earlier blocked Media HTTPS/MicroSD not retried.

32212e0/84a892e/30f51ae CI PASS. Added single-owner bounded request frame accumulator, 4096 bytes, fragmented delimiter, reject trailing bytes in supplied fragments, parse once, clear buffer. Host split/bounds QA; no actual TLS reads.

2c2dae4 request frame published, 71 split positions PASS. Added mock connection owner contract: 512-byte reads, 1s cooperative request budget, ready-session revalidation, typed parse to exchange, close callback on every outcome, no second request. Full host QA; target CI pending. Actual TLS/socket driver remains unqualified.

32212e0 diagnostic artifact independently verified; scratch removed. 2c2dae4 and 2b995a1 published; full host PASS. Next verify target CI, qualify ESP-IDF mbedTLS evidence and resource constraints, and establish a default-off target adapter design before any listener activation. Prior blocked Media HTTPS/MicroSD actions not retried.

2c2dae4/2b995a1 target CI PASS. Default-off POWERWATCH_LOCAL_MANAGEMENT_QA links synthetic in-memory GET exchange and mbedTLS server-config probe in opt-in target CI, requires retained peer cert, static workspace <=10 KiB. Default symbol absence/opt-in symbol presence and size output checked by CI. No handshakes/listener/keys. Target CI pending, runtime resource qualification open.

49f151d CI PASS; artifact 1118208 bytes SHA256 192f20203330777487ee0b6f396ad67a88abca2902093793cfb2a0900034db4f verified, scratch removed. 2b6c5c0 target QA probe published, CI 46596794218 pending. Shared workspace and permanent host size regression: x86_64 request 4112, response 4888, snapshot 104, session 56, combined workspace 9104 bytes. Limit 10240 excludes TLS, stack, driver and allocator overhead. No target runtime results yet.

f8edac6 CI PASS (46596976425): opt-in ELF workspace 0x2380=9088 bytes, image 1142029 bytes, DIRAM 140823/341760, IRAM 16384/16384. No actual target runtime or TLS heap measurement. Added exclusive ConnectionSlot with in-place per-connection lifetime, persistent snapshot, reuse only on confirmed closure, abandonment/cleanup-failure lock. Host tests; target CI pending.

0020a52 exclusive slot published, Host aggregate 9120 bytes. Added mbedtls_reader: caller must establish full non-resumed handshake, local peer, trusted time and required verification; actual verify result and borrowed DER leaf <=8192, SHA256 exact pin + principal/revision. Mock SDK with real SHA256 tests; opt-in target denied-path link check. No actual credentials, listener or handshake.

0020a52 target CI PASS, ELF workspace 9096 bytes; independently verified artifact 1118208 bytes SHA256 57123a44740d0742eb6ffc239df05af81d6a7620700fcaae8070569f7e873616; scratch removed. 7420ef6 reader extraction published/full Host QA PASS. Next confirm target CI, qualify transport evidence from actual mbedTLS handshakes and trusted time/provisioning, quantify memory/stack before listener. No previously blocked operations retried.

7d591a1/7420ef6 target CI PASS. Added independent QualifiedTime policy: expected authority, externally verified sequence, same monotonic instant, provisional 1s uncertainty/2s wall tolerance/5min lease, replay and expiry, revocation, monotonic rollback lock. No actual authenticated time source, wall-clock setter or SNTP trust promotion. Focused host fixture PASS.

7cf5b4b qualified time policy published/host PASS. mbedtls_reader now requires a QualifiedTime instance and current TimeCheck; removed the standalone trusted_time flag. Fixture denies expired, revoked, wrong-revision, shifted, never-qualified or invalidated clock before SDK calls. Full source qualification and actual handshake still required.

7d591a1 independently verified artifact 1118208 bytes SHA256 3334a20aae9a4074d49c2f7b26065d85f47e8cd5750841a8c5068e81eb78a141; scratch removed. 7cf5b4b time policy and aa11644 reader time-gate integration published/full Host QA PASS. Next verify new target CI and assess isolated pinned mbedTLS in-memory handshake qualification in the existing ESP-IDF CI environment, without real credentials or listener. Authenticated time source and continuous handshake-time checks remain open. Earlier blocked operations not retried.

f14a061/aa11644/7cf5b4b target CI PASS. Added separate native-mbedtls CI job using exact ESP-IDF v5.5.6 submodule 2b96dd8eebe880f304c69976b3c2fa0c5100cbb6 (3.6.7), native CMake build and C++ memory handshake fixture with production reader extraction. Synthetic certs, 7 scenarios and expiry, no sockets or publishing. Native build untested locally; strict source revision/cleanliness gate, CI pending. Not actual ESP target handshake.

c548b7d all four CI jobs PASS, pinned native mbedTLS 3.6.7 seven memory TLS cases. Independent default artifact 1118208 bytes SHA256 b67ee7222815769e3c8acbbc99abb0bcbc319805899813def3e106e471f481e8, scratch removed. Subsequent proposed continuous handshake-time gate tool operation blocked, no changes verified, not retried. Keep that gate open; no actual target handshake or listener. Other independent roadmap work remains.

7bc8205 CI PASS (46609127458). Independent status CSV schema 1 emits fixed 16 columns and one row, missing numeric cells empty, CRLF, no arbitrary strings. Shared JSON/CSV enum/resource/forecast bounds; invalid forecast slot/time suppresses end. Six independent parser/JSON parity fixtures and capacity sweep. Host QA; no route, history, storage or actual export transport. Prior blocked stages not retried.

dece39d CSV serializer published; six fixtures host PASS. Added common resource_diagnostics, strict 60s capture-age/future/consistency checks in projection and HTML/JSON/CSV, widened largest-block ratio, unknown ratio on zero free, Ukrainian dashboard age and ratio. No schema change, no live heap collector or admission claim. Full Host QA; target CI pending.

7bc8205 independently verified default artifact 1118208 bytes SHA256 7ac966dd10d6d676e228e2f6f97d8400414cdb1aed23bc040e8f98e1b98ffbcf; scratch removed. dece39d offline CSV and f1fe7be resource diagnostics published; extended freshness tests and full Host QA PASS. Next verify target CI; continue independent service configuration model or diagnostic resource collection qualification. No HTTP activation, history persistence, MicroSD or previous blocked operations.

f4e86b4 complete CI PASS (46614276816), CSV/resource regression confirmed. Added independent configuration inventory schema 1 for Wi-Fi/Shelly/Telegram/Healthchecks/schedule, separate intent/profile evidence, 60s age, invalid enums unknown, fixed bounded JSON. No credential inputs or read/write of actual profiles; no new route. Focused Host QA PASS.

f4e86b4 independently verified diagnostic artifact 1118208 bytes SHA256 f4137223bb9c41f71b0a4d73db2b31d85a449aa7dec309fb9b1b65683abd9ef8; scratch removed. f331f38 configuration inventory published, focused and CI Host/native PASS. Subsequent proposed resource capture integration blocked, no files or changes created, not retried. Keep live resource capture open. Next verify remaining CI and continue independent roadmap work without repeating blocked operations.

8ca06f3/f331f38 CI PASS. Started independent 0.8.0: HA voltage projection, three fixed sensor discovery messages and scalar states, 16 lowercase hex provisioned opaque ID, nonretained state, 10s HA expiry, 1s projected snapshot age. Host QA; no broker, credentials, runtime subscription or network. Prior blocked operations not retried.

c66c24a HA voltage projection published, focused host PASS. Added GEEK actual board-header compile fixture plus SDK defaults/partition cross-check, and candidate board qualification matrix. No new board enabled, no GPIO/SDK/partition changes, no physical acceptance.

8ca06f3 independently verified default diagnostic artifact 1118208 bytes SHA256 4fdf3a57b9ef67129a2c74ba00eac2956131ecf2e1a66cd4cd959602ecbc2b7c; scratch removed. c66c24a offline HA voltage projection and ca2275c baseline board consistency published; full Host QA PASS. Next verify target CI and continue independent HA offline availability/identity contract or candidate board documentation; no actual broker or new hardware activation. All prior blocked operations remain open and not retried.

22a93ae/ca2275c/c66c24a CI FAIL: host GCC format-security rejected no-argument format helper in HA unknown state. Firmware/local-hybrid/native-mbedtls PASS at 22a93ae. Corrected literal None formatting and enforced equivalent warning in focused test. New CI pending.

c580d77 format-security fix published, focused host PASS. Added HA shared availability topic, retained online/offline messages and eight-item offline startup plan (offline, three configs, three states, online); online requires fresh projected network-ready status, caller must establish prior broker acknowledgments. No actual MQTT lifecycle or transport. Host QA pending target CI.

22a93ae firmware job artifact independently verified 1118208 bytes SHA256 fc0b57ad33ab6685f46a10414e79d41d67ca3265888ec84c637609f416d61600 despite overall Host CI FAIL. c580d77 format-security fix and 95eb9db offline HA availability/startup plan published; full Host QA PASS. Scratch removed. Next confirm all-green CI and qualify explicit acknowledgment/order and identity lifecycle before MQTT transport. No prior blocked operations retried.

c580d77/95eb9db complete CI PASS. Added offline HA StartupTransaction: one outstanding ordinal bound to nonzero connection generation, exact confirmation, frozen fresh phase batch, 3s ACK/20s total cooperative budgets, terminal rejection on invalid confirmation, time rollback or cancellation. No broker driver, packet-ID mapping, real LWT or reconnect. Focused host PASS; target CI pending.

6c558b0 ordered startup transaction published/host PASS. Added offline ConnectionOwner with fixed identity, externally qualified five admission gates, fresh boot-local generation, pending/online/cleanup state, confirmed retirement only before reuse, cleanup-failure lock. Host reconnect/old ACK/admission tests. No actual MQTT connection, QoS mapping, LWT cleanup or ongoing publication; external owner obligations.

95eb9db all-green CI artifact independently verified 1118208 bytes SHA256 196ae93dbb88f65bcc5fe4ebd1edc9c0019ac81483ad9f778d434b596da606d2, scratch removed. 6c558b0 startup confirmation and c4902a6 reconnect owner published, full Host QA PASS. Next verify CI; ongoing state publication cadence and actual MQTT transport/lifecycle qualification remain open. No prior blocked operations retried.

928e538/c4902a6/6c558b0 CI PASS. Integrated PeriodicPublication with ConnectionOwner: 5s from previous batch completion, same frozen <=1s sample for all three phases/ACKs, one pending ticket, ordinal continues after startup, reject stale/rollback/invalid ACK, admission loss cleanup. Focused host QA; new target CI pending. No actual MQTT delivery.

96bea8d periodic model published/host PASS. Added default-off POWERWATCH_HA_QA and shared offline smoke for 8 startup and 3 periodic messages, simulated confirmations only, static workspace <=2 KiB. Host fixture executes same probe; opt-in ELF must link real HA next APIs and default ELF excludes QA entry. Target CI pending, no actual MQTT or ESP32 runtime qualification.

928e538 all-green CI artifact independently verified 1118208 bytes SHA256 deea065e39c5406d1fc2061a65b7c7c7a7611eaffd53ff3558ea732ec7fcdcce; scratch removed. 96bea8d periodic batches and 1111e27 shared default-off HA QA probe published; full Host QA PASS. Next verify target link CI, then actual MQTT transport qualification and HA compatibility remain open. No prior blocked operations retried.

ea66c9e/1111e27/96bea8d all CI PASS. Added offline MqttConfirmation: one pending ticket, exact boot-local generation, sequential ordinal, SDK message ID 1..65535, bounded 256 IDs no reuse, terminal failure/cancel latch. Host fixture; no real SDK callbacks, enqueue, retransmission or cleanup. Provisional finite test-session budget requires retirement or redesign before production.

d41018d offline MQTT confirmation mapping published; host size 552 bytes, 256 ID limit. Shared HA synthetic smoke now passes all eleven simulated ACKs through actual mapping with distinct packet IDs, target ELF symbol checks and unchanged 2048-byte workspace cap. No SDK driver or actual callback verification. Focused host smoke; target CI pending.

ea66c9e all-green CI artifact independently verified 1118208 bytes SHA256 90bdc8908e9d64ec8324e7521bcff9d8199ac395414af61063591f6988c35fa0; scratch removed. d41018d offline MQTT confirmation mapping and b6dfc8b mapped synthetic smoke published; full Host QA PASS. Next verify target link CI; qualify real SDK callback/event lifetime and evaluate finite ID history before actual transport. No prior blocked operations retried.

8ab0e29/b6dfc8b/d41018d CI PASS. ESP-IDF v5.5.6 esp-mqtt submodule 0e9ec171b448db2101ea537300976b7ffe595941: Kconfig MQTT_MSG_ID_INCREMENTAL default n; lib/mqtt_msg.c increments last_message_id when selected, skips zero. Replaced finite 256-entry test table with constant-space exact sequential policy after first ID, no wrap/reuse/gaps, all 65535 host fixtures. Actual SDK config unchanged. Requires exclusive incremental-ID client and qualified retirement before wrap; no actual MQTT transport.

3f8b22a incremental mapper published; 65535 IDs host PASS, mapping 40 B, shared HA workspace 1344 B. Added MqttEvents single-producer/single-consumer 8-event ring, copied generation/type/ID only, failure latch on disconnect/error/deleted/invalid/overflow, 10000 cross-thread handoffs. No actual SDK callback registration; serialized producer, cancellation checks and client destruction/drain prerequisites. Target CI pending.

8ab0e29 all-green CI artifact independently verified 1118208 bytes SHA256 6f891003bc421fd1ba41367433a48c9b9af1fb803bd94f7b8a882defd668e0d5; scratch removed. 3f8b22a incremental mapper and b42db58 SPSC event mailbox published, full Host QA PASS. Next verify target CI and qualify event dispatch/retirement contract before real SDK client. Default SDK configuration unchanged; actual transport and blocked operations remain open.

09ff4a3/b42db58 overall CI FAIL: target atomic<unsigned>::is_always_lock_free false. Host/native PASS. Replaced mailbox synchronization with scoped ESP-IDF portMUX task-context guard and host mutex; no nested locking, no external calls inside critical region. 256-byte revised mailbox size cap. Host fixture PASS; target CI pending.

f492924 mailbox synchronization fix published; host 208 bytes. Shared HA smoke now exercises copied connected/published events and deliberately submits synthetic ACK before binding enqueue return. Owner consumes only after binding and checks mailbox latch; opt-in ELF symbol checks added. No actual callback registration, network or runtime adapter. Host smoke PASS, target CI pending.

3f8b22a all-green CI artifact independently verified 1118208 bytes SHA256 5072e8668f979dd5aa96c54004e24b052c4021a4750ddb9372121c8ade40b8dc; scratch removed. b42db58/09ff4a3 Xtensa atomic assertion FAIL; f492924 synchronization correction and 6147605 queued early-ACK diagnostic published, full Host QA PASS. Verify new target CI before marking target fix complete. Next planned retirement/ID budget and actual transport callback lifecycle remain open. No previous blocked operations retried.

8f15493/6147605/f492924 CI PASS. Added explicit remaining-ID budget to ConnectionOwner::next, startup reserve (remaining startup + offline), periodic batch reserve (3 states + offline), planned retained offline at 1..3 IDs, 3s offline ACK deadline and distinct confirmed-offline flag. Real transport/outbox retirement still mandatory. Shared smoke starts at ID 65524 and ends at 65535 with offline ACK and synthetic cleanup. Host QA; target CI pending.

029448f ID reserve/near-wrap retirement published, Host PASS. Added MqttDispatch to bind owner, confirmation mapper and mailbox generations; waits for connected, leaves early ACK queued until enqueue result bound, rejects duplicate/unexpected events and failures, cancels on terminal cleanup. Shared smoke uses dispatcher through 12 publications. Host fault fixtures PASS, target CI pending. No actual SDK transport or cleanup.

8f15493 all-green CI artifact independently verified 1118208 bytes SHA256 683626489346a670ea327ca40179ec18c3fc0b79ef2a323bc51f3e6d768bc925; scratch removed. 029448f planned ID reserve/offline retirement and 12595fa event dispatch published; full Host QA PASS. Next verify target CI and qualify actual SDK callback registration/lifetime and transport/outbox retirement. No prior blocked operations retried.

17b999d/12595fa/029448f all CI PASS. Added MqttSdkEvents typed callback translation against ESP-MQTT header, one BEFORE_CONNECT and clean 3.1.1 CONNECTED, bound client identity, copied generation/ID, fault latch for all unexpected events. Host mock QA and opt-in target link pending. No actual SDK registration, client allocation or broker connection.

ea35c76 typed SDK callback adapter published; host mock PASS. Pinned SDK source reviewed: stop waits portMAX_DELAY and sends graceful disconnect; task closes transport and clears outbox before STOPPED_BIT; destroy stops if run then frees event loop/outbox, ignoring stop result. Added planned-only MqttRetirement ordered receipts after confirmed offline, checks generation and stop/empty/unregister/drain/destroy, locks on uncertainty. Shared smoke and failure tests host PASS. No actual SDK stop/destroy invoked; blocking wait and abnormal LWT/cleanup remain open.

17b999d all-green CI artifact independently verified 1118208 bytes SHA256 12f128d7cb678c20b8f8be4ed67d747c06dc1393692a63cf864d22524965cca3; scratch removed. ea35c76 SDK-typed synthetic callback adapter and 58c0efd planned retirement receipt model published; full Host QA PASS. Next confirm real-header target CI and address bounded actual SDK lifecycle/isolated transport qualification; no previous blocked operations retried.

8d9fbb8/58c0efd/ea35c76 all CI PASS. Added opt-in unstarted MQTT SDK client probe: synthetic .invalid hostname, SSL CA bundle and hostname checks, clean 3.1.1, retained QoS1 offline will, no auto reconnect, bounded configured buffers/outbox; init/register/empty/unregister/destroy only. Five mocked lifecycle faults and exact configuration checked. CI opt-in incremental IDs/deleted events/skip disconnected, real SDK symbols required. Default SDK config unchanged. No actual client execution or network on physical board; target link pending.

2def09f unstarted SDK lifecycle probe published; focused host PASS. Added CI exact ESP-MQTT gitlink check, default ELF exclusion of MQTT client functions and source call-site guard against live MQTT API use in main/components. Mock ANY enumerator aligned with real header. These are diagnostic isolation regressions, not a proof of absence of arbitrary network effects. Target CI pending.

8d9fbb8 all-green CI artifact independently verified 1118208 bytes SHA256 e1d9d354ba7317c1513cbef9643ff66da94f73b63f07258869f4347459a5482d; scratch removed. 2def09f unstarted client diagnostic and cd2938e CI isolation guards published; full Host QA PASS. Next verify real SDK link and guards in CI, then qualify actual runtime in isolated hardware/emulator and running-client teardown before live MQTT. No previous blocked operations retried.

2026-12-01 15:37 Gateway SSH restored; bc26dd0 clean and synced, 2def09f/cd2938e/bc26dd0 all CI PASS. Added docs/mqtt-runtime-acceptance.md with separate HA-only build, unstarted SDK and future running-client test gates. No identified GEEK or Xtensa emulator; physical tests NOT RUN. Removed unsupported provider retrieval assertions from current YASNO docs and header comment; source schema remains provisional, tests unchanged. No previous blocked operations retried.

545b4bd acceptance documentation and provider evidence correction published. Added dedicated ha-only-compile CI job with exact SDK gitlink, HA-only opt-in config, unrelated options off, ELF symbols, temporary QA package checksum/layout, config hash and compiler/size evidence; no upload or runtime. Local workflow syntax/contract check pending target CI.

bc26dd0 all-green default artifact independently verified 1118208 bytes SHA256 87a0fb12aa3c3d0c66640cbb409266d77505e9465531e9b5cebc14efaf93b272; scratch removed. 545b4bd runtime acceptance plan and b09405d dedicated HA-only build published, full Host QA PASS. Next verify fifth CI job and exact target output. Actual runtime/isolated broker gates remain open; no unidentified serial access or previous blocked operation repeated.

b09405d all five CI jobs PASS (46658730439; HA-only job 142682160741). Replaced one-shot unstarted SDK probe with 100-cycle default-off diagnostic, static persistent workspace, fresh generation per cycle, terminal result latch, context retention on failed destroy, one-tick delay between successful cycles. Host mock 100 cycles and faults at 1/50/100; actual resource/timing and hardware runtime unqualified. Target CI pending.

b2f4f58 all-five CI PASS; default artifact independently verified 1118208 bytes SHA256 8ec1ed4bb1ef4e74767642ffa4d11bd8e0f5a110895094128168a41f95b4ae95; scratch removed. Earlier per-call timing/stricter callback edit blocked, not retried; lone BEFORE_CONNECT limitation remains. No physical MQTT runtime evidence. Continue independent ESP-NOW design/host fixtures, no radio activation.

3fc0f0a MQTT CI evidence published. Added independent espnow_projection, proposed 40-byte voltage-only frame (fixed header, nonzero source/boot/sequence LE64, three LE16 tenths, reserved zero). Exact length and value validation, fresh network-ready DeviceStatus <=1s, golden byte/4001 voltage fixtures. No radio, auth, replay protection, receiver or control. Host QA; target CI pending. Earlier blocked MQTT timing edit not retried.

b3cd1f9 provisional offline ESP-NOW voltage frame published, focused and full Host QA PASS, radio call-site check PASS. Next verify target CI and continue independent peer/boot admission design with no radio activation. MQTT physical runtime and blocked edits remain open.

76f54d3/b3cd1f9 all five CI PASS. Added offline VoltageReceiver fixed nonzero source/boot/peer/revision, four externally qualified gates, strictly increasing sequence (no replay refresh), local receipt queue age <=1s, display expiry at 5s, terminal admission loss/rollback/revoke. No actual peer authentication, secure boot enrollment, persistence or remote measurement-age proof. Host QA; target CI pending. No radio or control.

7c24740 offline ESP-NOW receiver published, Host PASS, receiver 104 bytes. Added shared synthetic frame/receiver smoke with default-off POWERWATCH_ESPNOW_QA and opt-in combined target symbol checks, default and HA-only exclusion. No SDK radio APIs. Host smoke PASS; target CI pending.

76f54d3 all-five CI PASS, default artifact independently verified 1118208 bytes SHA256 ee7cfe3b31e49b859c76c24da71e4e45afca8f9c622fc833a6d5974f5b38902a; scratch removed. 7c24740 receiver and ad7531e default-off smoke published; full Host QA and radio call-site check PASS. Next verify new target CI and independent session/restart admission design. Actual authentication, radio coexistence, runtime QA and earlier blocked operations remain open.

33aa14c/ad7531e/7c24740 all five CI PASS. Added offline SessionAdmission: fixed source/peer/revision, verified loaded watermark, external fresh epoch evidence, strictly increasing boot epoch, exact proposed checkpoint and durable readback before releasing binding. One session per instance; reboot requires newer sender epoch. No real persistence, cryptography, anti-rollback store, receiver ownership enforcement or radio. Shared smoke uses synthetic commit receipt. Host QA; target CI pending.

a3247c8 session epoch admission published, Host PASS, 48-byte owner. Added PWEC v1 44-byte checkpoint codec: source/peer/revision/epoch LE64, CRC32 and canonical header, zero epoch only structurally valid; independent Python struct/zlib fixture, all 352 single-bit corruptions. No NVS or actual rollback protection. Host QA; target CI pending.

33aa14c all-five CI PASS, default artifact independently verified 1118208 bytes SHA256 233ca33f099ad804626031074ee6ff57156770f7add1c26446b49c24a1f30b3a; scratch removed. a3247c8 session admission and 0b12915 checkpoint codec published; full Host QA PASS. Next verify target CI and bind checkpoint bytes to the synthetic admission/receiver lifecycle, then qualify actual persistence and authenticated freshness independently. No radio, production or prior blocked operation changes.

3c4cbbe/0b12915/a3247c8 all five CI PASS. Proposed checkpoint/session/receiver integration edit blocked by tool safety; verified HEAD unchanged and clean; not retried. Independent board qualification work: non-touch Waveshare ESP32-S3-LCD-1.47 candidate, public community pin table and Espressif octal reserved GPIO33–37 guidance, vendor wiki/product direct fetch 403. Added host memory-pin compatibility fixture; GEEK map rejected for octal mode, candidate partial map passes only conflict checks. No new board profile, pin changes, SDK changes or hardware admission. Host test PASS; target CI pending.

3c4cbbe all-five CI PASS, default artifact independently verified 1118208 bytes SHA256 85d98c1d074e7b4b9f4aa00f63493bbdf553e195d5db286cf7e1a7ae48102c0e; scratch removed. 330ebf3 octal candidate pin conflict research and fixture published, full Host QA PASS. ESP-NOW integrated session receiver edit blocked, unchanged, not retried. Candidate hardware schematic/revision and actual test device unqualified. Next verify new CI and continue independent board/reliability qualification, no previous blocked operations retried.

9d2b03e/330ebf3 all five CI PASS. Started independent 0.9.0 reliability work: verified actual 3072-byte partition binary and ESP-IDF v5.5.6 gen_esp32part.py; added exact six-record unsigned GEEK binary table verification, MD5 marker/prefix/padding, independent literal host fixtures and corruption tests even with recomputed checksums. No flash, bootloader, signature or OTA changes. Target CI pending. Earlier blocked operations not retried.

1803cb7 partition gate published, 10 test groups and actual baseline PASS. Added strict 8192-byte erased initial OTA metadata, exact DIO/16MB/80m write arguments and duplicate JSON rejection. Host QA and verified baseline; no current-device metadata or app-only OTA operations. Target CI pending.

1803cb7 and 3324333 published: exact partition binary and erased initial OTA metadata/canonical flash arguments/duplicate JSON gates. 13 focused groups and full Host QA PASS. Actual 9d2b03e artifact independently passed enhanced verifier, app 1118208 B SHA256 abfbe3d02485676241bc74640585f7b8fe8c020c115583cd5b553c79959ebaad. Scratch removed. Next verify new target CI, design independent release identity and app-only OTA authentication/rollback qualification. No actual OTA, previous blocked operations not retried.

ee9165e/3324333/1803cb7 all five CI PASS. Added tools/ota_manifest.py candidate canonical ASCII app-only manifest schema 1, strict release version and uint64 sequence, source and image/layout digests, 6 MiB image bound, exact fields and JSON bytes, offline compatibility and digest checks. 10 host fixture groups. No release manifest generated for actual firmware; current PROJECT_VER remains 0.1.0-dev. No signature, trusted release state, actual image-format qualification or OTA. CI pending.

e85d4f1 manifest and version policy published, 10 fixture groups PASS. Added host-only OpenSSL Ed25519 verifier for canonical manifest with domain PowerWatch OTA manifest v1 plus NUL, exact 44-byte SPKI and 64-byte signature, explicit trusted public-key SHA256. Ephemeral synthetic test keys, 7 fixture groups; no real release keys, signed firmware, target signature support or OTA authorization. Host CLI trust/layout/version inputs remain external. CI pending.

ee9165e all-five CI PASS; enhanced default artifact independently verified 1118208 bytes SHA256 9c59de12445b9fe1f77446dd31a84ac354fd3264dd8fce84e37e9bc218597b43; scratch removed. e85d4f1 app-only manifest and 386fe5c Host Ed25519 signature qualification published, 17 new fixture groups and full Host QA PASS. Next verify CI, qualify pinned target cryptographic algorithm support and release trust/boot validation contract without actual OTA. Current PROJECT_VER 0.1.0-dev, no signed release. Previous blocked operations not retried.

11e8499/386fe5c/e85d4f1 all five CI PASS. Reviewed actual pinned mbedTLS gitlink 2b96dd8eebe880f304c69976b3c2fa0c5100cbb6: PSA EdDSA constants exist but native crypto_config.h enables ECDSA/P256, no EdDSA/Twisted Edwards entries; ESP-IDF Kconfig enables ECDSA/P256 by default. Added native CI signature capability probe: RFC8032 public-key import status (not a verification claim), real P256 SHA256 OpenSSL-to-mbedTLS 7 fixture cases, temporary keys, default target config checks. No algorithm migration, production signature, target execution or OTA. Native/target CI pending.

6332dfb capability probe published; native-mbedtls and Host CI PASS at collection, full run pending; log not yet available. Reviewed ESP-IDF v5.5.6 app_update/esp_ota_ops.c and bootloader_support/src/bootloader_utility.c: rollback-enabled NEW -> PENDING_VERIFY, next boot unconfirmed -> ABORTED. Added independent pure Python boot reconciliation model: verified confirmed/candidate identities, durable PREPARED/APPROVED stages, current qualified health, exact running/selected slot, separate approval/mark-valid/commit-floor intents. Seven synthetic groups including restart/rollback and unknown evidence lock. No actual journal, self-test, OTA APIs, eFuse changes, or bootloader configuration. CI pending.

6332dfb all-five CI PASS; default artifact independently verified 1118208 bytes SHA256 e5b435a4f7b424d8a5bfef269d6f67ca8cc96840bb0f30239160bd399674cd1c; scratch removed. Native mbedTLS 3.6.7 P256 SHA256 7 fixtures PASS, Ed25519 PSA import -135; P256 provisional target candidate, no fallback or v1 change. 728e608 offline boot policy 7 groups and full Host QA PASS. Next verify CI, qualify separate explicit P256 profile/key encoding and target crypto execution, and durable journal/health deadline before any real OTA. No prior blocked operation retries.

2026-12-12: main 4b0dba6 all-five CI PASS. Independent QA branch adds C++ periodic cadence advisory (10/15/60s desired, existing 60s delivery floor retained), strict target-independent compilation and full Host QA PASS. No live delivery, OTA, flash or runtime wiring. Continue exact-head target CI, acknowledged snapshot binding and existing reliability roadmap (explicit signature profile, durable journal).

2026-12-12: 6bc74da all-five CI PASS; downloaded default QA artifact independently verified. New offline periodic measurement adapter uses existing voltage projection admission, typed copied values and explicit thresholds. Strict C++17 and full Host QA PASS. Target CI next; ACK model and runtime binding remain open. No physical changes or live delivery.

2026-12-12: 47e2133 all-five CI PASS (49012051879); downloaded default firmware 1118208 bytes, SHA256 1791d5f3fd182e5db7eb0e51a5a782b70617206fd55e503518fd83c4462b2d31, integrity/layout PASS, scratch removed. Independent measurement context compatibility and publication timestamp ordering added; strict C++17 and full Host QA PASS. Boot identity, durable receipt binding and runtime activation remain open. No flash or live delivery.

2026-12-13: 481b894 all-five CI PASS, prior independently verified artifact. Independent boot-local voltage history ring (120 records, host ABI 1936 bytes), strict C++17 and full Host QA PASS. No runtime wiring, SD write or flash. Earlier blocked cadence change not retried. Next optional persistence format, retention/recovery and source/owner integration.

2026-12-13: 50b8c6a all-five CI PASS. Previous record prototype integrated against real VoltageHistory headers. 192 single-bit corruptions, 73 prefix lengths, invalid and out-of-order tail checks, strict C++17/full Host QA PASS. No SD I/O or runtime integration. Next bounded streaming and boot/source scope. Earlier blocked operations not repeated.

2026-12-13: f0ddfc8 exact CI 49066424998 PASS. Bounded HistoryStream now matches in-memory prefix inspection across 5256 fragment/prefix combinations, host ABI 80 bytes, strict C++17/full Host QA PASS. No file I/O, boot/source header, runtime activation or flash. Next header and bounded file reader qualification. Earlier blocked operations not repeated.

2026-12-13: 073919f exact CI 49080232470 PASS. Added independent 24-byte journal scope header, strict C++17 and full Host QA PASS. Header binds expected private IPv4 and nonzero boot ID, not authentication. Next bounded header-plus-record reader; no SD I/O or flash.

2026-12-13: faf2e8e exact CI 49081407578 PASS. Combined HistorySegment checks expected meter/boot header before accepting records; 9312 fragment cases and full Host QA PASS, host ABI 152 bytes. No file I/O, repair, source authentication or runtime wiring. Next bounded file-reader contract.

2026-12-13: 7bcd827 exact CI 49082765424 PASS. Bounded FILE adapter (256-byte read buffer, 1 MiB declared extent ceiling), host temporary-file tests and read-error classification PASS; full Host QA PASS. No filesystem mount, physical SD operation, runtime wiring or flash. Next stable extent and optional storage lifecycle qualification.

2026-12-13: 4c2ea43 exact CI 49083972865 PASS. Added seekable logical extent observation and bounded file inspection with before/after size classification. Temporary-file host tests and full Host QA PASS. No guarantee against same-size changes; caller must exclude writers. No SD I/O or runtime integration. Next optional storage ownership and retention policy.

2026-12-13: 8384da2 exact CI 49084802612 PASS. Added default-disabled rotation and logical free-space advice, 1 MiB segment and provisional 4 MiB reserve; strict C++17/full Host QA PASS. No file creation/deletion, SD I/O or runtime activation. Next exclusive storage lifecycle and allocation/retention qualification.

2026-12-13: 8a891c2 exact CI 49086336766 PASS. Independent offline default-disabled inspection owner, single active claim, scope/sequence checks and fault latch; strict C++17/full Host QA PASS. Not a mutex or actual file lease, no write admission, SD I/O or runtime integration. Next owner-bound inspection result and task lifecycle qualification.

2026-12-13: 43d63f8 exact CI 49087412468 PASS. HistoryInspectionOwner invokes bounded inspection internally with active scope instead of accepting external results. Strict C++17 and full Host QA PASS on temporary files. Still single-task, caller-owned stream and writer exclusion; no physical SD I/O or runtime integration. Next actual task ownership/read-only admission.

2026-12-13: d70e312 exact CI 49088212755 PASS. Read-only coordinator serializes the existing inspection owner via nonblocking mutex acquisition. 160 concurrent host fixture calls, lifecycle tests and full Host QA PASS. Not a FreeRTOS task or filesystem lease. No SD operation, write or flash. Next target lifecycle and resource qualification.

2026-12-13: 35fb4da exact CI 49089649071 all five PASS. Maximum history extent fixture passed, 43,689 records / 1,048,560 bytes, five optimized host runs 25.699–25.944 ms. Full Host QA PASS. Added isolated target compiler job, native object-only probe PASS, target CI pending. No link, task launch, SD operation or firmware activation. Next actual target evidence and resource review.

2026-12-13: ddf3893 exact CI 49090033563 all six PASS. Xtensa GCC 14.2.0 prior reader static frame 528 B, probe 272 B, record decode/extent observation 48 B each. Added incremental one-chunk HistoryReadSession, synchronous adapter retained, strict C++17/full Host QA PASS, host state 232 B, maximum extent 43,689 records PASS. Native target-probe compile PASS with provisional 320 B session-object budget; new target CI pending. No hardware/task activation or SD mutation. Next target resource evidence and stream lifetime/cancellation design.

2026-12-13: 8c03319 exact CI 49090743936 all six PASS. Xtensa synchronous reader frame 592 B, probe 272 B, decode/extent 48 B each. Added explicit in_progress/cancelled states and incremental SizedHistoryReadSession. Seven cancellation boundaries and full Host QA PASS, host objects 232/344 B, native compile probe PASS. Target CI pending for 448 B sized-session budget and cancellation symbol. No asynchronous interruption, stream lease, physical SD access or runtime activation. Next target evidence and task-owned stream lifecycle.

2026-12-13: dc12ba3 exact CI 49092988503 all six PASS. Xtensa static frames sized step 352 B, synchronous sized adapter 720 B, coordinator probe 208 B, cancel probe 416 B, decode 48 B. Added one-shot HistoryReadTask with move-only owned stream, explicit close status, cancel/fault/abandon closure. Strict C++17/full Host QA PASS, Linux descriptor checks, host object 472 B. Native object-only probe PASS, target 640 B budget CI pending. Close failure not injected. No physical SD, task launch or runtime activation. Next target evidence, close-error fixture and scheduling contract.

2026-12-13: bbffd55 exact CI 49096542102 all six PASS. Xtensa owned probe 544 B, cancel probe 656 B, coordinator probe 496 B, sized step 352 B, sized constructor 96 B. Added ten glibc synthetic close-EIO cases, strict C++17/full Host QA PASS. No runtime changes or physical SD I/O. Next caller-driven monotonic step scheduling and deadline checks.

2026-12-13: d3f72a2 close-EIO checkpoint published; CI 49107693532 started. HistoryStepSchedule implements minimum interval, exclusive elapsed budget, terminal cancellation/clock error and finish. Virtual-time task fixtures, strict C++17 and full Host QA PASS. Native compile-only probe PASS, provisional 64 B target object budget. No actual task, SD I/O or firmware activation. Next owner-bound scheduling service and target evidence.

2026-12-13: d3f72a2 and b0155d9 exact CI both six PASS; target timing probe 32 B static. Added single-owner HistoryReadService combining scheduling and one-shot task, distinct terminal reason and close status. Strict C++17/full Host QA PASS; 12 synthetic EIO closures, host object 536 B. Native compile-only probe PASS, 768 B provisional target budget CI pending. No hard I/O deadline, actual task or SD operation. Next target evidence and task dispatch/latency contract.

2026-12-13: 89b70f2 exact CI 49112645576 six PASS, service probe static frame 624 B. Added HistoryReadDispatch pre/post clock and tick duration observations, terminal overrun/rollback disqualification, active cancellation. Full Host QA PASS, host object 584 B, native compile-only probe PASS. Target 896 B budget pending CI. Constructor/post-observation cleanup not timed in tick stats. No actual task, SD operation or firmware activation. Next target evidence and isolated task identity/clock/lifecycle harness.

2026-12-13: 27cade6 exact CI 49115680892 six PASS, dispatch probe 656 B static. Added HistoryTaskAdapter with caller-provided identity, signed microsecond timer fixture, negative and submillisecond rollback rejection, consistent diagnostic clock_error. Final strict C++17/full Host QA PASS, host object 616 B, native compile-only probe PASS. Target 960 B budget pending CI. No actual TaskHandle_t lookup, task launch, synchronization, physical SD I/O or runtime activation. Next isolated SDK identity/clock and lifecycle qualification.

2026-12-13: 76d6927 exact CI 49118022749 all six PASS; identity probe static frame 736 B. HistorySdkTask binds current SDK task identity and signed ESP timer, rejects initial negative and submillisecond rollback, provides owner-only stack high-water sampling. Strict C++17/mock SDK/full Host QA PASS, host object 632 B. Native isolated archive probe PASS; actual IDF archive compile CI pending, provisional 1024 B budget. No real task creation, firmware link/flash, SD I/O or runtime activation. Next actual SDK evidence and isolated runtime lifecycle/stack/latency criteria.

2026-12-13: 1c6e4aa exact CI 49120667902 all six PASS; actual SDK archive and three API references verified, SDK probe static frame 640 B. Added isolated read-only memory fixture with 64 records, clean/cancel/corrupt cases, bounded polls and provisional 2 s elapsed/50 ms tick/2048 B remaining stack gates. Strict C++17/full mock SDK Host QA PASS. Actual SDK compilation of fmemopen fixture pending. No real task creation, firmware link/flash, SD or production mutation. Next actual SDK evidence and isolated executable/runtime acceptance.

2026-12-13: 85e975e exact CI 49121523689 all six PASS; SDK memory fixture static frame 2192 B, drive 176 B, prepare 96 B, expected 32 B. Added isolated app_main with all three case reports and aggregate PASS/FAIL, provisional 8192 B main stack. Native entry test/full Host QA PASS. CI isolated ELF link, symbol/size/hash check pending. No upload, execution, flash, SD or production change. Next isolated link evidence, then separately approved available runtime test environment.

2026-12-13: d2562ea exact CI 49123559832 all six PASS, isolated ELF link confirmed, SHA256 56495912fe37b1d1ae1ba13ab2cf286c0ddc350f032177c54bb168c7fcb13952, section totals 146989/52828/372333 B. Added bounded offline transcript checker with independent case/step/poll/stack/timing gates. Four focused unittest methods and full Host QA PASS. Transcript PASS only validates format/thresholds, not provenance or actual execution. No target execution, flash, physical SD or production mutation. Next actual isolated runtime qualification in approved available environment; independent offline work only until then.

2026-12-13: 3b5eb8a exact CI 49124473666 all six PASS. Hardware execution still unqualified. Independent 0.7 history CSV page export: 16 rows/page, 1536 B provisional buffer, boot-local time/source scope, missing vs measured zero. Strict C++17, independent Python parser, all 120 retained rows/eight pages and full Host QA PASS. Native compile-only probe PASS, target CI pending. Caller must provide immutable/exclusive ring across pages; no route, SD, task activation, flash or production mutation. Next target evidence and immutable export snapshot consistency.

2026-12-13: bd30401 exact CI 49125700070 all six PASS, CSV probe 48 B/page 176 B static. HistoryExportSnapshot owns const ring/scope copy; eight pages byte-identical despite 960 subsequent source appends, empty/invalid/buffer tests PASS. Full Host QA PASS, host object 1952 B, native compile-only probe PASS, provisional target 2176 B bound pending CI. Caller excludes writes at construction; no runtime, route, SD or production mutation. Next target evidence and bounded export session/lifetime.

2026-12-13: 24c85c3 exact CI 49127272607 all six PASS, snapshot probe 2016 B static. Added HistoryExportSession using existing ReadSession, exclusive 5000 ms lifetime, bound peer and sequential snapshot pages. All seven peer mutations, deadline/rollback, empty/invalid/short-buffer and no restart tests PASS. Full Host QA PASS, host object 2032 B, native compile-only probe PASS; 2304 B provisional target budget pending CI. Page generation is not delivery, caller owns buffer and evidence; no route/runtime/SD/production mutation. Next target evidence and offline consumer/workspace contract.
