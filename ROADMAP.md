# Roadmap

**Release scope (owner decision 2026-12-02):** cardless power monitoring is the primary product. Persistent voltage history and MicroSD are optional enhancements, not core release gates. Volatile history is separately optional. Core monitoring, LCD, Healthchecks/SvitloBot and Telegram text notifications must not depend on either history mode. NVS configuration and delivery transaction state are distinct from voltage history.

## 0.1.0 — Foundation
- [x] Architecture and GEEK schematic review; board profile.
- [x] Pure C++ conservative mains-state model and host test harness.
- [x] ESP-IDF boot diagnostics scaffold; no network or GPIO writes.
- [x] Foundation target compile and app identity recorded (6d667ea; evidence/foundation-ci.md).
- [x] LCD diagnostic target build and retained QA artifact verified (7299248; docs/evidence/lcd-ci.md).
- [ ] Board backup/recovery and serial boot acceptance.
- [x] LCD diagnostic and button debounce implementation and target compile.
- [ ] Physical LCD/button acceptance.
- [x] SD metadata/NVS schema probes and target compile (a639d4a; docs/evidence/storage-ci.md).
- [x] CI artifact verification and independent download verification (a962de3).
- [ ] Physical NVS acceptance (core configuration/delivery state).
- [ ] Optional physical SD acceptance (not a core release gate).
- [x] Pure Wi-Fi connection policy (disabled default, bounded timeout/backoff, stale attempt rejection).
- [x] ESP-IDF STA adapter and NVS opt-in reader; target compile and retained artifact verified (3114956).
- [ ] Physical STA/DHCP/reconnect qualification.
- [x] Versioned single-blob Wi-Fi settings and private offline NVS image generator (host QA).
- [x] Real SDK synthetic NVS generator fixture (54f64b6).
- [x] Main-loop serial resource diagnostics and bounded cadence (host and target CI PASS, artifact verified at 234cfe4).
- [ ] Physical provisioning, authenticated device-side onboarding and hardware resource qualification.

## 0.2.0 — Independent monitoring integrations
- [x] Host-only single-owner service scheduling policy, independent retry/backoff and cancellation gate.
- [x] Host-only HTTPS endpoint/status/response-budget policy.
- [x] ESP HTTPS GET adapter target compile (54f64b6); not yet live.
- [x] Actual HTTPS adapter source tested with mocked SDK (no network).
- [ ] Transport runtime TLS, real deadline, cancellation, SDK log redaction and memory qualification.
- [x] Clock plausibility policy (host QA); explicit SNTP adapter and linked offline boot admission smoke target compile and artifact verified (672d4d0).
- [x] Live HTTPS qualification, time expiry tests and corrected Host QA (target CI PASS, 6ba9ea2).
- [x] Actual HTTPS worker source with SDK mocks, immutable callback binding (target CI PASS, 2be3203/abdee68).
- [x] Shared nonblocking qualified clock owner and bounded local clock capture (target CI PASS, 5dd6513/1d14d26).
- [x] Verified external estimate alignment and single-capture ingress (target CI PASS, ddba7b6/f120222).
- [x] RFC 8573 candidate CMAC, exact response timestamp validation and offline authenticated session (native/target CI PASS, 7302fa4/91f3f77).
- [ ] Bounded UDP exchange (blocked), hardware entropy, authenticated time transport and chrony interoperability.
- [ ] Select and qualify an authenticated UTC source, including cold-boot trust, independent authorization and physical timing measurements. No automatic SNTP promotion.
- [ ] Physical boot smoke and SNTP/time qualification.
- [x] Host-only Healthchecks UUID endpoint/health semantics and SvitloBot opt-in/supply/heartbeat throttle policy.
- [x] Host dispatch controller with heartbeat throttle, opt-in, cancellation and cleanup ownership.
- [x] Dispatch-to-HTTPS bridge and Healthchecks response integration tested with mocked SDK.
- [x] Disposable loopback TLS fixture with real host certificate verification (7 tests).
- [x] Single-owner transport mailbox host QA; FreeRTOS worker target CI and independent artifact verified (9499721).
- [x] Runtime supervisor with worker bridge and host regression tests; target CI PASS (f9972a1).
- [x] Ping reachability policy with confirmation, freshness and unknown-state handling (host QA).
- [x] Private IPv4 ICMP packet policy and raw socket adapter implemented; host packet QA and target CI PASS (283ac92).
- [x] Same-subnet private unicast admission with fresh STA IP/netmask (host QA and target CI PASS, 0267def).
- [x] Single-owner ping cadence and cancellation/cleanup policy (host QA).
- [x] Opt-in periodic Ping Worker, expiring diagnostic snapshot (host and target QA PASS, artifact verified at 7bf2f64).
- [ ] ICMP hardware QA, configuration and ping-to-Telegram.
- [x] Fresh STA readiness publication and host freshness policy; target CI PASS (f942e08).
- [ ] Periodic configuration source and real runtime activation; ESP32 TLS fixture qualification and Custom URL hardware QA.
- [ ] SvitloBot heartbeat adapter; policy-aware mains/UPS mode; opt-in only.

## 0.3.0 — Shelly
- [x] EM.GetStatus response decoder, actual SDK cJSON host QA and target CI PASS; artifact verified at 2043cd5.
- [x] Fixed read-only LAN HTTP GET transport, bounded response and mocked SDK QA; target CI PASS (a14d437).
- [x] Strict SHA-256 Digest challenge/response policy and independent vector host QA.
- [x] SHA-256 Digest transport wiring, mock SDK and target CI PASS; exact artifact verified (7ddcde0).
- [x] Single-owner measurement cadence and expiring snapshot; periodic Digest-required worker target CI and independent artifact PASS (dd53b20).
- [ ] Real meter Digest/identity and worker hardware qualification, settings activation.
- [x] Opt-in Shelly reachability inference and dedicated power Healthchecks signal policy (host QA).
- [x] Target-bound sequential dual-probe worker and paired freshness policy (host and target CI PASS, cd9a6c2).
- [x] Hybrid configuration model, bound RPC/ping evidence and dedicated power-check dispatch settings (host and target CI PASS, 1a717a7).
- [x] Versioned hybrid profile and explicit read-only NVS adapter (host/mock and target CI PASS, 54df8e4).
- [x] Hybrid supervisor periodic-step API, dedicated HTTPS worker bridge, host and target CI PASS (52d0873).
- [x] Combined private Wi-Fi/Hybrid offline NVS generator, Python/C++ byte compatibility and host/SDK CI PASS (f8525d4).
- [x] IP-bound Shelly Digest credential profile and private combined image support (host/mock and real SDK target CI PASS, cbaf174).
- [x] Explicit default-off local hybrid lifecycle, NVS/STA admission and configured LCD wiring (host and target CI PASS, d713ff4).
- [x] Explicit external power-check runtime lifecycle, live admission and cancellation/drain host and target CI PASS (31768e2).
- [x] HTTPS dequeue-time STA/clock readiness recheck and hardware acceptance matrix (target CI PASS, b5e2136).
- [ ] External Healthchecks periodic activation, independently qualified time/transport, physical outage tests.
- [x] Conservative outage transition and baseline policy with host QA.
- [x] Shelly measurement clock-fault handling and common voltage envelope (target CI PASS, 39f5d2c/589ac11).
- [x] Integrated cardless local measurement, display and message policy lifecycle; paired reachability clock-fault handling (target CI PASS, 27613cb/f132d54).
- [x] Production Shelly worker linked against deterministic SDK/task mocks: opt-in, cadence, Wi-Fi gap, RPC failure, recovery, terminal cleanup fault and task creation failure (host QA PASS; target CI pending).
- [x] Volatile latest-event publication with sequence and loss-of-continuity semantics (host and target CI PASS, 0c1791a).
- [x] Pure three-phase monitor display model, stale/invalid/pending distinction (host QA).
- [x] LCD stripe monitor renderer and explicit display adapter (host QA, corrected target CI PASS, f0ea75c).
- [x] Button-controlled diagnostic/monitor mode and change-only refresh (host and target CI PASS, 7d82984).
- [x] Compact Ukrainian monitor labels/glyphs, host raster QA and target CI PASS; independent artifact verified (456da8a).
- [x] Hybrid LCD projection and separate Ukrainian suspected-outage state (host and target CI PASS, 4b9fe95).
- [x] Separate default-off and opt-in compile-only CI checks; scratch cleanup on exit (all three CI jobs PASS, cb9e120).
- [ ] Configured hybrid-mode physical LCD acceptance.
- [ ] Durable event delivery, validated live observations, phase/power thresholds and required delivery state persistence. Optional SD voltage journal is tracked separately.

## 0.4.0 — Telegram
- [x] Host-only message intent policy: confirmed return, edit/create, sequence gaps and uncertain delivery.
- [x] Logical delivery transaction, scoped identity, pending attempt and reconciliation policy (host QA).
- [x] Host-only 429 cooldown, conservative retry budget and ambiguous-response lock.
- [x] Versioned 64-byte delivery state codec with CRC32 and pending operation recovery (host QA).
- [x] Bot API response decoder with real SDK cJSON host QA and target CI PASS (0c19439).
- [x] Storage-independent exclusive delivery owner and simulated atomic commit/readback/crash QA.
- [x] Explicit NVS delivery adapter, mocked commit/readback QA and target CI PASS (8ef8a73).
- [x] Delivery record v2 and atomic persistent cooldown/429 settlement (host QA).
- [x] Bounded Telegram text request encoding, UTF-8 and pending operation validation (host and target CI PASS, b314b04).
- [x] Ukrainian three-phase voltage text projection, bound measured evidence and host/target CI PASS (8f14662).
- [x] Single-caller delivery chain with mock POST, committed pending-state check, change-only edits, 429 and ambiguous-result recovery tests.
- [x] Manual fixed-endpoint HTTPS POST adapter with mocked SDK and disabled linked smoke (target CI PASS, 628c011).
- [x] Explicit chunked response framing, bounded decoded-body drain and overflow rejection (host and target CI PASS, 6080a78).
- [x] Explicit single-step Telegram NVS/POST driver bridge, one-shot live gate and response-buffer cleanup (host and target CI PASS, 8a5b9d8).
- [x] Delivery record v3 bot-ID scope, immutable runtime token and mismatch rejection (host and target CI PASS, 72c195a).
- [x] Private Telegram profile, read-only NVS and combined offline provisioning (host and SDK target CI PASS, 4fd6e6e).
- [x] Review-bound boot-rebind proposal retaining message identity and cooldown, rejecting pending/latched states (host and target CI PASS, c4d3063).
- [x] Explicit reviewed boot rebind NVS commit/readback, retired maintenance owner and failure QA (mock and target CI PASS, bc41c83).
- [x] Explicit fresh-device initialization, absent-key-only commit/readback and mock/target CI PASS (d5e8eb4).
- [x] Authenticated getMe response identity verifier (host and target CI PASS, 4758835; no live request).
- [x] Read-only getMe/getChatMember request builders, channel administrator permission decoder (host and target CI PASS, ce1fa7b).
- [x] One-shot ordered getMe/member preflight required by explicit runtime configuration (host/mock and target CI PASS, 5c12f0e).
- [x] Separate explicit FreeRTOS Telegram worker, boot-lifetime reservation, lifecycle and disabled smoke (host and target CI PASS, df066d5).
- [x] Validate durable scope/cooldown before preflight; persist authenticated read-only 429 and latch worker (host and target CI PASS, 8e9b4a6).
- [x] Process-wide exclusive DeliveryNvs instance lease across reads, writes and maintenance; mock and target CI PASS (15de835).
- [x] End-to-end TelegramRuntime host test using actual NVS/POST adapters, SDK mocks and pinned cJSON, target CI PASS (15f5a97).
- [x] Shared outbound worker lease, nonblocking contention and cleanup-failure latch; host and target CI PASS (014973b).
- [ ] Physical NVS power-loss qualification, owner-approved initialization/rebind invocation, rotation and single-writer runtime wiring; authenticated HTTPS transport.

## 0.5.0 — V5 graphics
- [x] Four-bit indexed row-stream PNG encoder, bounded scratch, independent zlib/CRC and golden-pixel host fixture and target CI PASS (b345212).
- [x] Provisional three-phase 720x480 layout, restricted Ukrainian glyphs, explicit missing/zero and golden-pixel QA, target CI PASS (c95fec4).
- [x] Exact PNG stream length for future bounded media transport, linked denied diagnostic smoke (host and target CI PASS, 5e442d7).
- [x] Elapsed-time chart axis, explicit gap cutoff, same-column handling and independent golden-pixel QA, target CI PASS (bfb45c5).
- [x] Offline sendPhoto multipart stream, fixed caption, exact length and independent MIME/PNG decode, target CI PASS (bafc086).
- [x] Offline editMessageMedia multipart with exact message ID and InputMediaPhoto attachment, independent MIME QA and target CI PASS (68525be).
- [x] Delivery record v4 explicit text/photo kind, text runtime isolation and offline media request binding to exact pending record; target CI PASS (6e6b0a2).
- [x] Photo response type validation, strict integer lexemes and contradictory-success rejection, target CI PASS (6bd5311).
- [x] Independent media delivery chain with fresh bound report snapshot, typed owner, dedup, rotation and host failure QA, target CI PASS (0620c7b).
- [x] Bounded timed history projection, compact RAM ring, snapshot adapter and explicit collection scheduler; target CI PASS through d877a30/e077d43.
- [x] Direct projection and default-off synthetic diagnostic; target CI PASS (978f2bb/c904999).
- [x] Default-off local live collection and minute aggregation; target CI PASS (02b489e/41362c2); hardware execution pending.
- [x] Optional fixed history record, prefix scanner, writer, Linux file QA, VFS adapter, segmentation, SD lifecycle and mount adapter; corrected stacked CI PASS through ea5132b.
- [x] Default-off MicroSD metadata diagnostic; ordinary boot no longer requires probing a card (target CI PASS, 278e20c).
- [x] Cardless current-voltage Telegram cycle, create/edit/outage/restore and dedup (host SDK mocks and target CI PASS, 1d42e9b).
- [ ] Physical core cardless runtime and live notification qualification, including history disabled.
- [ ] Optional V5 report/media delivery with bounded RAM history; final design and memory acceptance.
- [ ] Optional persistent history runtime, namespace, quotas, MicroSD power-loss and recovery qualification. Not a prerequisite for cardless release.

## 0.6.0 — Energy schedules
- [x] Provider-neutral normalized schedule model, scoped UTC intervals, freshness and emergency/unknown projection (target CI PASS after cb6ae9e).
- [x] Scoped single-owner schedule cache, revision rollback/conflict handling and stale-view invalidation (target CI PASS after cb6ae9e).
- [x] Bounded Europe/Kyiv civil-time conversion (2026–2027 rule snapshot), spring gap/fall fold rejection, independent zoneinfo oracle, target CI PASS (6294843).
- [x] Provider-neutral local schedule interval normalization with full civil dates, DST day lengths and UTC overlap QA, target CI PASS (9ba0c27).
- [x] Independent Ukrainian schedule display model with source, explicit local offset and known interval end, target CI PASS (aec4e31).
- [x] Rolling 24-hour schedule timeline, 48 half-hour buckets, full-coverage/mixed/gap policy and publication age expiry, target CI PASS (05f85df).
- [x] Independent 135x240 schedule LCD raster, shared glyphs, 48 cells and three golden RGB565 fixtures, target CI PASS (926adf6).
- [x] Shared LCD DMA transfer path and opt-in unavailable-only schedule diagnostic page, default page cycle unchanged, target CI PASS (5abe623).
- [x] Independent 720x320 indexed forecast PNG, qualified cache snapshot, explicit forecast label, 48 cells and three golden fixtures, target CI PASS (690de15).
- [x] Provisional offline typed YASNO daily minute adapter, conservative waiting/emergency/DST policy, target CI PASS (182420c).
- [x] Offline coherent 1–3-day YASNO batch and cache replacement, midnight/invalid revision/failure QA, target CI PASS (0451192).
- [x] Versioned default-disabled schedule profile and explicit source admission prerequisites, target CI PASS (b26e368).
- [ ] Official provider contract qualification, JSON/HTTP source adapters, live LCD/report integration and physical UI acceptance.

## 0.7.0 — Local management
- [x] Independent typed diagnostic status projection, fresh measured voltage, separate forecast, bounded resources/service states, target CI PASS (0a4ad76).
- [x] Offline versioned JSON status response, fixed field allowlist, bounded serialization and independent parser QA, target CI PASS (c9582f1).
- [x] Offline Ukrainian read-only HTML dashboard, bounded streaming and independent parser QA, target CI PASS (d143fd2).
- [x] Offline exact GET route allowlist and explicit disabled/local/secure/authenticated admission policy, target CI PASS (8ee867f).
- [x] Bounded nonblocking diagnostic snapshot handoff, expiry and concurrent reader QA, target CI PASS (fd97382).
- [x] Offline bounded HTTP response preparation, fresh snapshot admission, exact Content-Length and restrictive headers, target CI PASS (d5509df).
- [x] Offline one-request connection admission and revalidation lifecycle, bound principal/policy revision and expiry, target CI PASS (48f19db).
- [x] Offline single-exchange adapter contract, revalidation around bounded writes, cooperative response budget and workspace reset, target CI PASS (94ef926).
- [x] Offline bounded exact HTTP/1.1 GET request parser with Host binding and ambiguity rejection, target CI PASS (30f51ae).
- [x] Isolated host mTLS MemoryBIO qualification with synthetic certificates, trust/usage/identity rejection and separate exact-leaf reader authorization fixture, CI PASS (84a892e).
- [x] Bounded one-shot request frame accumulation with split-boundary and trailing-byte QA, target CI PASS (2c2dae4).
- [x] Offline single-request connection adapter with bounded fragmented reads, session revalidation and mandatory close callback, target CI PASS (2b995a1).
- [x] Default-off target local-management link/config QA probe, target CI PASS (f8edac6); runtime unqualified.
- [x] Shared static workspace limit, host ABI regression and target ELF size 9088 bytes (f8edac6).
- [x] Exclusive one-connection workspace, fresh request lifetime, persistent snapshot and close-failure latch, target CI PASS (0020a52).
- [x] mbedTLS reader-evidence extraction and exact pinned leaf authorization, SDK mock/real SHA256 fixtures, target CI PASS (7420ef6).
- [x] Boot-local qualified time admission from independently verified source evidence, source/revision binding, replay, expiry and rollback policy, CI PASS (7cf5b4b).
- [x] Require a fresh QualifiedTime lease at reader-evidence extraction instead of a standalone trusted-time Boolean, target CI PASS (aa11644).
- [x] Native pinned mbedTLS 3.6.7 memory handshake fixture, seven real TLS scenarios, CI PASS (c548b7d).
- [ ] Authenticated time source and continuous handshake-time qualification.
- [x] Offline single-snapshot CSV schema 1, bounded output and independent JSON parity QA, target CI PASS (dece39d/f4e86b4).
- [x] Offline resource diagnostics: consistent freshness, largest-block share and Ukrainian dashboard sample age, target CI PASS (f4e86b4).
- [x] Offline non-secret configuration inventory, independent intent/profile state, bounded JSON and freshness QA, CI PASS (f331f38/8ca06f3).
- [ ] Authenticated Web UI, actual configuration owner integration/writes and live resource collection. CSV history/transport remains optional.

## 0.8.0 — Optional integrations and board profiles
- [x] Offline Home Assistant MQTT voltage discovery/state projection, exact opaque identity, nonretained states and freshness fixtures, CI PASS (95eb9db).
- [x] Existing GEEK board constants/SDK defaults/OTA layout consistency regression and candidate-board qualification matrix, CI PASS (95eb9db).
- [x] Offline shared availability topic, Last Will payload candidate and ordered startup-message plan, CI PASS (95eb9db).
- [x] Offline ordered startup transaction with one outstanding publication, connection-bound confirmation, coherent phase batch and timeout/cancellation QA, CI PASS (6c558b0).
- [x] Offline connection ownership with boot-local generations, external admission and cleanup-failure lock, CI PASS (c4902a6).
- [x] Offline periodic coherent phase batches, bounded cadence, continuous publication ordinals and confirmation regression, CI PASS (96bea8d).
- [x] Default-off target HA synthetic exchange link probe, target CI PASS (1111e27).
- [x] Offline QoS confirmation ID binding with bounded no-reuse history, exact generation and ordinal, CI PASS (d41018d).
- [x] Confirmation mapping in shared default-off target HA probe, target CI PASS (b6dfc8b).
- [x] Constant-space incremental-ID confirmation model, all 65535 IDs, wrap/gap rejection, CI PASS (3f8b22a).
- [x] Offline bounded single-producer/single-consumer callback event mailbox with terminal fault and overflow latch, corrected Xtensa compile CI PASS (f492924).
- [x] Target HA smoke with queued synthetic callbacks, including callback-before-enqueue-return ordering, CI PASS (6147605).
- [x] Offline packet-ID budget, complete phase batch reserve, confirmed offline retirement and near-wrap shared smoke, CI PASS (029448f).
- [x] Offline single-owner MQTT event dispatcher, early callback ordering, generation/connection admission and terminal faults, CI PASS (12595fa).
- [x] ESP-MQTT SDK typed callback translation, clean MQTT 3.1.1 admission and synthetic fault fixtures CI PASS (ea35c76).
- [x] Planned-retirement receipt ordering, stop/outbox/unregister/drain/destroy and no reuse on uncertainty CI PASS (58c0efd; synthetic only).
- [x] Unstarted SDK client lifecycle probe and opt-in incremental-ID/SSL/clean-session configuration, CI PASS (2def09f/cd2938e).
- [x] Dedicated MQTT runtime acceptance plan, no physical execution (docs/mqtt-runtime-acceptance.md).
- [x] Dedicated HA-only target build and effective config/ELF/layout checks, CI PASS (b09405d).
- [x] Bounded 100-cycle unstarted SDK diagnostic, terminal fault handling and persistent context quarantine, CI PASS (b2f4f58; physical execution pending).
- [ ] Runtime acceptance MQ-A01–A07 on an identified test board or qualified emulator.
- [x] Offline proposed ESP-NOW voltage-only 40-byte wire format, exact bounds, golden byte fixture and freshness projection, CI PASS (b3cd1f9).
- [ ] Actual MQTT transport, acknowledged availability lifecycle, Home Assistant live compatibility.
- [x] Offline ESP-NOW single-source receiver, external admission gates, boot-local replay watermark, receipt expiry and terminal revocation, CI PASS (7c24740).
- [x] ESP-NOW default-off shared target synthetic smoke, CI PASS (ad7531e).
- [x] Offline one-session epoch admission with scoped watermark proposal and exact durable receipt gate, CI PASS (a3247c8).
- [x] Offline 44-byte session checkpoint codec, independent CRC/LE oracle and 352 single-bit corruption tests, CI PASS (0b12915).
- [ ] ESP-NOW authenticated peer/boot admission, replay/freshness policy, qualified radio coexistence and live QA.
- [x] 8 MiB PSRAM candidate documentation and host memory-pin conflict fixtures; no candidate firmware admission.
- [ ] Independently qualified 8 MiB PSRAM boards.

## 0.9.0 — Reliability
- [x] Exact unsigned GEEK binary partition table verification, MD5/padding/flags and independent negative fixtures, CI PASS (1803cb7).
- [x] Exact erased initial OTA metadata, canonical flash settings and duplicate JSON rejection, CI PASS (3324333).
- [x] Proposed canonical app-only release manifest and offline image/layout/version/sequence checks, CI PASS (e85d4f1).
- [x] Host-only Ed25519 signature inspection with explicit external key pin, domain-separated manifest and ephemeral test keys, CI PASS (386fe5c).
- [x] Pinned native mbedTLS P-256 signature capability and target config checks, CI PASS (6332dfb); Ed25519 import not successful.
- [x] Offline boot reconciliation/confirmed floor policy, synthetic interruption and rollback matrix (host QA).
- [x] Separate proposed P-256 v2 host signature profile, ephemeral-key fixtures, CI PASS (ae096cf).
- [x] Bounded C++ mbedTLS exact-byte authentication and native interoperability, CI PASS (7ac19fd); no device execution.
- [x] Offline rollback clearance bound to exact failed candidate identity, CI PASS (85c41ca).
- [x] Proposed 108-byte host journal encoding, all 2592 single-bit mutations rejected, CI PASS (62aad2e).
- [x] Portable C++ journal codec, 2916-record Python parity and target CI PASS (6139d9e).
- [x] Independent unsigned GEEK QA artifact digest/layout verification (6139d9e).
- [ ] Journal transition guard; previous implementation attempt was blocked and not published.
- [ ] Exclusive journal owner, independently qualified NVS persistence and power-loss recovery.
- [ ] Signed OTA, rollback, recovery, interruption/fault tests, long-running hardware QA.

## 1.0.0 — Acceptance
- [ ] Owner hardware acceptance and safe migration from existing bots; core cardless mode must work without voltage history or MicroSD. Optional history qualification is separate.
