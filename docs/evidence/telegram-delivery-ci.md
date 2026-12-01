# Telegram delivery development QA

- e42f659aac058eee07f63bc3c02541c7372d6100, run 46458036290: CI PASS, 64-byte record host QA.
- 0c194390f6212ea509a2e4e51aceeb8714dfeac7, run 46459155653: CI PASS and exact artifact independently verified. App 1087360 bytes; SHA256 8a2c512fb43948575b8ea6f7c606e55fe98767042e93c741592af36f6cb8e63e.
- Decoder source compiled; this artifact predates the explicit linked Telegram boot smoke.
- 97e8fed: storage-independent owner host QA PASS.
- 8ef8a73: NVS adapter mock QA, full host and pinned cJSON regression PASS. Target CI still running when checked.
- No physical NVS power-loss test, live message, real credentials, signed release or production modification.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46459155653
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46459689068

## Text preparation increment
- 31768e2, b5e2136 and 05f24ec958b6f0aa1cae8cd095cd7e37311f624d: target CI PASS.
- 05f24ec958b6f0aa1cae8cd095cd7e37311f624d, run 46521138126: diagnostic artifact independently verified, application 1097744 bytes; SHA256 027a625e5fd8d94f26c94eccfb55ed209612449283e88015108058356eb8c0df. Temporary verification copy removed after collecting evidence.
- b314b04: bounded Telegram create/edit request, strict UTF-8 and JSON escaping; host regression PASS.
- 8f14662: bound measured voltage text and request-planning fixture; host regression PASS.
- No real Telegram messages, tokens, new device configuration or physical qualification. Request encoder and projection are host-tested header code, not an active target sender.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46521138126

## Mock chain and manual POST adapter
- b314b04, 8f14662f0188e6e8e2a0ab39d6642ab4cba706fd, 5849cf4: CI PASS.
- 8f14662f0188e6e8e2a0ab39d6642ab4cba706fd, run 46521926656: diagnostic artifact independently verified, application 1097744 bytes, SHA256 3a7686f8a1c7f0c65c948e0bf8d86dc0632d32f740f072d090580aecd75bb684. Verification scratch removed. Text projection was host-tested header code, not an active sender in this artifact.
- ba5f8bc: host integration QA with SDK cJSON, mock POST, persisted pending record, volatile dedup, rotation, ambiguous response and 429.
- 628c011: both host suites PASS, SDK mock manual POST adapter and disabled linked admission smoke. Target qualification must be confirmed separately. No live credentials, external requests or physical acceptance.
- Initial POST response framing intentionally rejects chunked and unknown-length bodies; cooperative budget and SDK secret-log handling require hardware qualification.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46521926656

## Chunked framing and admitted driver bridge
- 628c0112cb8fe5c5add8a6d35b2bcdffed05d733, run 46522943389: all three CI jobs PASS; independently verified diagnostic artifact, application 1099248 bytes; SHA256 85af4882a4d3f788d198a4e02c8609d3ccc31c782d6103beef767f221fac3d99. Scratch removed.
- d1055aa: all three CI jobs PASS.
- 6080a78: explicit chunked framing, cached body drain/overflow and contradictory header mock tests; full host regression PASS.
- 8a5b9d8: one-shot POST driver and explicit NVS delivery runtime step, live gate checks and response buffer cleanup; both host regression suites PASS. Target CI pending at evidence collection.
- No actual Telegram traffic, credentials, device activation or physical qualification. Boot reconciliation, immutable bot identity binding, secret-log qualification, actual SDK parser tests and hard deadline remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46522943389

## Bot scope, private profile and boot recovery proposal
- 6080a78, 8a5b9d86680ed719ac63f669a60ce162aed01031, 7ef5558: all three CI jobs PASS.
- 8a5b9d86680ed719ac63f669a60ce162aed01031, run 46565482217: diagnostic artifact independently verified, application 1104784 bytes; SHA256 af3f2ad6f74c6d87c4f048152491e2184c93ed8727015cbb970682664b35d78d. Verification scratch removed.
- 72c195a: bot-scoped 72-byte delivery record v3, immutable token, full host/cJSON QA PASS; 72 corruption checks.
- 4fd6e6e: 160-byte Telegram profile, Python/C++ fixture, read-only NVS and combined offline provisioning host QA PASS. Actual SDK fixture/target CI pending at publication.
- c4d3063: reviewed boot rebind proposal, full host QA PASS, no NVS application.
- No real credentials, network requests, flash, initialization or recovery writes. Bot identity verification and permissions, approved commit/readback, physical NVS/TLS and dedicated task remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46565482217

## Reviewed maintenance and bot identity verification
- 72c195a, 4fd6e6e57e1fefc461a520f99c79660be9bd1b82, c4d3063 and e7b4f1e: target CI PASS.
- 4fd6e6e57e1fefc461a520f99c79660be9bd1b82, run 46567881286: real SDK provisioning fixture and target CI PASS; diagnostic artifact independently verified. Application 1105920 bytes, SHA256 4695808767f7b21e2e13619d39fd1cfa1591c1decb07fe6395391334070b8bb8. Scratch removed.
- bc41c83: reviewed boot rebind NVS commit/readback, stale approval and failure injection; full host QA PASS.
- d5e8eb4: fresh-device absent-key-only initialization, eight fault groups, full host QA PASS.
- 4758835: getMe identity verifier, 17 synthetic assertions, pinned SDK cJSON regression PASS.
- New target CI must be checked separately. No live credentials, getMe calls, flash or NVS maintenance performed. Real identity/permissions, qualified admission, exclusive worker lifecycle and physical power-loss testing remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46567881286

## Read-only preflight
- bc41c83, d5e8eb4, 4758835 and 7d6394481018df537938ad854419e5ec6cfc7581: CI PASS.
- 7d6394481018df537938ad854419e5ec6cfc7581, run 46568955364: diagnostic artifact independently verified, application 1106032 bytes, SHA256 c3d06c5520fb8b174d772c4ecbe0a8d4b1b54880598a2d2432896a337913c450. Scratch removed.
- ce1fa7b: read-only request allowlist/builders and channel member permission decoder; both host regression suites PASS.
- 5c12f0e: ordered identity/member preflight, one-shot explicit runtime configuration, fixed endpoint mock checks and cJSON exchange fixtures; both host suites PASS.
- No actual Telegram requests, real credentials, flash or maintenance writes. Latest target CI must be confirmed separately. Startup rights snapshot only; preflight cooldown across reboot, physical TLS/time qualification, exclusive worker and actual authorization remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46568955364

## Dedicated worker and durable startup
- ce1fa7b, 5c12f0e and 72dcab530315a8b6eb8d4776d6c9d273bc8916a3: target CI PASS.
- 72dcab530315a8b6eb8d4776d6c9d273bc8916a3, run 46570475032: diagnostic artifact independently verified, application 1106192 bytes, SHA256 ed36d29661a700dbc364d422a03bfa2e62db9ab9cea87f62ba29e51ea455dd67. Verification scratch removed.
- df066d5: explicit dedicated FreeRTOS worker lifecycle, boot-lifetime reservation and disabled linked smoke. Full host QA PASS.
- 8e9b4a6: durable scope/cooldown precedes preflight; read-only 429 persisted without pending send or attempt allocation. Both host regression suites PASS.
- Latest target CI pending at collection. No real requests, flash, NVS writes or automatic startup. Caller-exclusive maintenance/transport ownership, physical stack/TLS/time qualification, full runtime fault injection and continuous permissions remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46570475032

## Exclusive storage and end-to-end runtime
- df066d5, 8e9b4a6 and 5918e8bca9405433de8f553451d298955afc045a: target CI PASS.
- 5918e8bca9405433de8f553451d298955afc045a, run 46572529186: diagnostic artifact independently verified, application 1110240 bytes; SHA256 969f7623a3462140491d9b6da4077e94bc959e967f9b0e8618b4f9b43e5d10d4. Verification scratch removed.
- 15de835: exclusive DeliveryNvs lease; competing maintenance/read and cross-thread access denied before SDK I/O. Both host regression suites PASS after correcting a shadowed test context.
- 15f5a97: actual TelegramRuntime, NVS and POST adapters with pinned cJSON and mocked SDK; end-to-end host QA PASS.
- New target CI pending at collection. Shared outbound transport arbitration, physical NVS/TLS/FreeRTOS qualification and live admission remain open. No real traffic, flash or maintenance writes.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46572529186

## Shared transport and independent graphics foundation
- 15de835, 15f5a97 and c69c64fd039c3ce31edb11544a5f18c566b89243: all three CI jobs PASS.
- c69c64fd039c3ce31edb11544a5f18c566b89243, run 46573234507: independently verified diagnostic artifact, application 1110320 bytes, SHA256 771b4a41a647fa5f943f4ab9ef55fcd930717b39faf55e2ce5aed2e9128665dc. Scratch removed.
- 014973b: shared outbound HTTPS arbitration, cross-thread contention, cleanup latch, atomic generic task reservation and runtime cleanup-failure propagation. Both host regression suites PASS.
- b345212: independent four-bit indexed PNG streaming encoder, maximum dimensions and sink failure tested, exact pixel/CRC/zlib decode PASS. Target CI pending at collection; no active report renderer or media delivery.
- No live requests, physical device or NVS/SD writes. Physical qualification and continuous admission remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46573234507
