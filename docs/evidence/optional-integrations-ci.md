# Optional integrations QA evidence

- 8ca06f3b107de65e4ad0edcfd714570f1366fe03, run 46616581842: all four CI jobs PASS; independently verified default diagnostic artifact integrity/layout PASS, app 1118208 bytes, SHA256 4fdf3a57b9ef67129a2c74ba00eac2956131ecf2e1a66cd4cd959602ecbc2b7c. Scratch removed.
- f331f38, run 46616135675: all four CI jobs PASS. Configuration inventory target compile confirmed.
- c66c24a: offline HA voltage discovery and state projection; three entities, ten messages, exact topic/identity, unknown versus zero, stale/future/offline input, retain policy and independent JSON fixture PASS.
- ca2275c: actual GEEK header compiled, thirteen GPIO checked, SDK defaults and partition capacity/OTA symmetry regression PASS. No hardware or GPIO changes.
- Full Host QA PASS. New target CI checked separately; no actual MQTT broker or HA instance, ESP-NOW, new board activation, production changes or physical flash.
- Prior blocked Media HTTPS, MicroSD, continuous handshake-time gate and live resource capture operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46616581842

## Availability and compiler regression
- c66c24a, ca2275c and 22a93ae7af89017578dc444b136509a788ab663d: overall CI FAIL due to host GCC -Werror=format-security on the no-argument None format helper.
- 22a93ae7af89017578dc444b136509a788ab663d run 46618599810: firmware, local-hybrid-compile and native-mbedtls jobs PASS; host FAIL. Independent default firmware integrity/layout PASS, 1118208 bytes, SHA256 fc0b57ad33ab6685f46a10414e79d41d67ca3265888ec84c637609f416d61600. This is not an all-green CI artifact. Scratch removed.
- c580d77: corrected None formatting and added explicit format-security warning to the focused fixture. Focused host PASS.
- 95eb9db: shared availability topic, retained online/offline and eight-item offline startup plan. Extended independent fixture (18 messages) and full Host QA PASS. Online requires fresh network-ready status. Delivery acknowledgments, exclusivity, LWT configuration and live MQTT/HA remain open.
- New target/CI results tracked separately. No actual broker, hardware or production changes. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46618599810

## Ordered confirmation and reconnect ownership
- c580d77 and 95eb9db50d709f9f5f7b98377e4fc8b694944191: complete CI PASS. GCC format-security regression resolved.
- 95eb9db50d709f9f5f7b98377e4fc8b694944191, run 46619943853: independent default diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 196ae93dbb88f65bcc5fe4ebd1edc9c0019ac81483ad9f778d434b596da606d2. Scratch removed.
- 6c558b0: one outstanding startup publication, connection-bound confirmation, frozen coherent phase batch, timeout, stale sample, replay and cancellation QA PASS.
- c4902a6: offline fixed identity and boot-local generation owner, external admission, stale ACK rejection, confirmed retirement and cleanup-failure latch. Focused and full Host QA PASS.
- Provisional confirmation/overall budgets 3s/20s; frozen sample age <=1s through online confirmation. No actual MQTT driver, broker PUBACK mapping, ongoing publishing, retained cleanup or transport resource qualification. All remain open, as do earlier blocked operations.
- No production, physical or actual broker changes. New target CI tracked separately.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46619943853

## Periodic measurement batches and target diagnostic
- 6c558b0, c4902a6 and 928e538374c67807238bb62df7329062e29ca7ea: all four CI jobs PASS.
- 928e538374c67807238bb62df7329062e29ca7ea, run 46621250995: independent default artifact integrity/layout PASS, application 1118208 bytes, SHA256 deea065e39c5406d1fc2061a65b7c7c7a7611eaffd53ff3558ea732ec7fcdcce. Scratch removed.
- 96bea8d: periodic coherent three-phase batches, five-second minimum interval after completion, frozen snapshot age <=1s, continuous connection-bound ordinals, timeout/rollback/invalid ACK cleanup. Focused and full Host QA PASS.
- 1111e27: default-off POWERWATCH_HA_QA, shared synthetic 8 startup and 3 periodic publication smoke, host workspace 1304 bytes, compile-time limit 2048. Full Host QA PASS. New target CI tracked separately; no target runtime or live MQTT claims.
- Provisional limits are not network guarantees. No actual transport, PUBACK mapping, LWT cleanup, hardware flash or production change. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46621250995

## Offline MQTT confirmation identity
- 96bea8d, 1111e27 and ea66c9e207ccfbf23056ce7f5c87c052eb36a1ef: all four CI jobs PASS.
- ea66c9e207ccfbf23056ce7f5c87c052eb36a1ef, run 46623902457: independent default artifact integrity/layout PASS, application 1118208 bytes, SHA256 90bdc8908e9d64ec8324e7521bcff9d8199ac395414af61063591f6988c35fa0. Scratch removed.
- d41018d: offline one-ticket confirmation mapper, valid 16-bit IDs, 256-ID no-reuse history, exact generation and sequential ordinal; host fixture PASS, 552 bytes.
- b6dfc8b: shared offline smoke maps eleven synthetic acknowledgements, 1856-byte Host workspace under 2048-byte cap; full Host QA PASS. New target CI tracked separately.
- The finite no-reuse budget is provisional and unsuitable as a production session limit without evaluation. Real SDK event serialization, retransmission, outbox retirement, broker behavior and live HA remain open. No actual transport or production changes. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46623902457

## Incremental packet identities and callback mailbox
- d41018d, b6dfc8b and 8ab0e29e5025dc7271ecd82ee3fffd2b94bccc25: all four CI jobs PASS.
- 8ab0e29e5025dc7271ecd82ee3fffd2b94bccc25, run 46625196379: independent default diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 6f891003bc421fd1ba41367433a48c9b9af1fb803bd94f7b8a882defd668e0d5. Scratch removed.
- ESP-IDF v5.5.6 ESP-MQTT gitlink 0e9ec171b448db2101ea537300976b7ffe595941 reviewed via exact source: incremental IDs optional, default random; incremental allocator skips zero. No SDK configuration change.
- 3f8b22a: constant-space exact sequential ID policy after first ID; all 65535 IDs, no wrap/reuse/gap fixtures PASS. Host mapper 40 bytes versus 552, shared HA workspace 1344 versus 1856. Actual transport must qualify dedicated incremental mode and planned retirement before wrap, including explicit offline publication.
- b42db58: bounded eight-event SPSC copied mailbox, 10000 ordered host cross-thread handoffs, fault/overflow latch; 168-byte host size. Full Host QA PASS. Actual SDK callback lifetime, producer serialization, transport admission and cleanup not qualified. New target CI tracked separately.
- Initial focused compile failed due to shell argument quoting; corrected before commit. No live broker, hardware or production changes. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46625196379

## Target mailbox synchronization and queued confirmation smoke
- 3f8b22ab773cd01d9d563d40e7c6e957cf034dec, run 46628711914: all CI jobs PASS; independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 5072e8668f979dd5aa96c54004e24b052c4021a4750ddb9372121c8ade40b8dc. Scratch removed.
- b42db58 and 09ff4a3: target firmware and local-hybrid compile FAIL, Host/native-mbedtls PASS. Xtensa atomic<unsigned>::is_always_lock_free assertion failed (mqtt_events.hpp:34).
- f492924: corrected synchronization with scoped ESP-IDF task-context portMUX critical section and Host mutex, no external calls under guard. Host mailbox 208 bytes, 256-byte cap, 10000 ordered handoffs PASS. Target CI pending at collection.
- 6147605: shared offline smoke exercises queued connected and eleven early ACK events, binds enqueue return before taking event, checks failure latch before owner advance. Host aggregate 1552 bytes under 2048 cap. Full Host QA PASS. Opt-in target ELF checks added, target CI pending at collection.
- No actual SDK callback, broker, network transport or physical device changes. Planned retirement before ID wrap, transport lifetime, cleanup and hardware contention qualification remain open. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46628711914
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46629170876

## Planned retirement and event dispatch
- f492924, 6147605 and 8f1549324b55d3c6a1ca823fe5ddc7bdb2ac160c: all four CI jobs PASS; target synchronization correction and queued callback link confirmed.
- 8f1549324b55d3c6a1ca823fe5ddc7bdb2ac160c, run 46634359147: independent default diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 683626489346a670ea327ca40179ec18c3fc0b79ef2a323bc51f3e6d768bc925. Scratch removed.
- 029448f: explicit startup and three-phase batch ID reserve, retained offline publication at idle boundary before wrap, three-second offline confirmation budget, distinct confirmed-offline/transport retirement. Host boundary and failure fixtures PASS.
- 12595fa: shared single-owner event dispatcher waits for connected, binds enqueue result before consuming queued early ACK, checks generation/admission and cancels on faults. Seven fault groups plus mismatched mapper generation; shared twelve-publication near-wrap smoke PASS. Host aggregate workspace 1560 bytes under 2048-byte cap, dispatcher separately on stack. Full Host QA PASS. New target CI tracked separately.
- Synthetic retirement and acknowledgements only. Actual SDK callback registration, broker session/outbox cleanup, real TLS/time, long-running hardware QA and prior blocked operations remain open. No production or device changes.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46634359147

## SDK callback translation and planned retirement receipts
- 029448f, 12595fa and 17b999d3a02d25d46e0e23b93353f88d00a91ebf: all four CI jobs PASS.
- 17b999d3a02d25d46e0e23b93353f88d00a91ebf, run 46636998730: independent default artifact integrity/layout PASS, application 1118208 bytes, SHA256 12f128d7cb678c20b8f8be4ed67d747c06dc1393692a63cf864d22524965cca3. Scratch removed.
- ESP-IDF v5.5.6 ESP-MQTT gitlink 0e9ec171b448db2101ea537300976b7ffe595941 reviewed via pinned header/source. STOPPED_BIT follows transport close/outbox clearing; stop waits portMAX_DELAY, graceful disconnect can suppress LWT, destroy may internally call stop without checking its result.
- ea35c76: SDK-typed event translation, immutable client identity, one BEFORE_CONNECT and clean 3.1.1 CONNECTED, published ID only, terminal unexpected event rejection. Synthetic host mock QA PASS; opt-in real header target link probe.
- 58c0efd: planned-only ordered receipt gate for confirmed offline, stop, empty outbox, unregister, callback quiescence and destroy. Wrong order/generation, failure at each step and missing offline proof tested; no reuse on uncertainty. Shared synthetic smoke, full Host QA PASS. New target CI tracked separately.
- No actual SDK client registration, MQTT start/stop/destroy, broker session or hardware activity. Actual blocking API lifetime, abnormal cleanup, LWT and live transport remain open. No production change; previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46636998730

## Unstarted SDK client diagnostic and isolation guards
- ea35c76, 58c0efd and 8d9fbb81fcd08cd4b740ccecce68e7ed9a31226e: all four CI jobs PASS.
- 8d9fbb81fcd08cd4b740ccecce68e7ed9a31226e, run 46644613467: independent default artifact integrity/layout PASS, application 1118208 bytes, SHA256 e1d9d354ba7317c1513cbef9643ff66da94f73b63f07258869f4347459a5482d. Scratch removed.
- 2def09f: fixed synthetic SSL/clean MQTT 3.1.1 configuration for reserved .invalid hostname, retained QoS 1 offline will, disabled auto reconnect, configured 1024-byte buffers and 2048-byte outbox. Actual SDK init/register/empty/unregister/destroy entry points only in opt-in diagnostic; host mock configuration and five failure paths PASS. Never starts client. Target link pending at collection.
- cd2938e: added CI exact ESP-MQTT gitlink, default ELF MQTT exclusion and application live-call source guard. Local source guard PASS, full Host QA PASS. Target CI tracked separately.
- First grep with set -e returned exit 1 for no matches; corrected invocation confirmed no direct live MQTT call sites. No physical execution, actual SDK resource measurements, real network or production changes. Running client stop, event quiescence and abnormal retirement remain unqualified. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46644613467

## Dedicated HA-only acceptance build
- bc26dd02664cb6dd8f316841b7b74dea949fb8f8, run 46647635301: all four CI jobs PASS. Independent default artifact integrity/layout PASS, application 1118208 bytes, SHA256 87a0fb12aa3c3d0c66640cbb409266d77505e9465531e9b5cebc14efaf93b272. Scratch removed.
- Gateway SSH restored on 2026-12-01 15:37. No identified GEEK or installed Xtensa emulator; actual runtime tests NOT RUN. No serial port opened.
- 545b4bd: separate documented MQTT acceptance gates and correction of unsupported provider retrieval/schema assertions. YASNO typed fixtures remain provisional, no live provider claims.
- b09405d: dedicated fifth CI job ha-only-compile, unrelated opt-in features disabled, exact pinned SDK/config checks, real SDK symbols, flash package verification and size/hash evidence. Local YAML and shell syntax/contract PASS; full Host QA PASS. Target CI tracked separately.
- No opt-in artifact upload, physical flash, broker session or production changes. No previous blocked operations retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46647635301

## Repeated unstarted client diagnostic
- b09405d (46658730439), acce2de (46659020439), and b2f4f58e74f1e036a20d1fd31f4aa785552a5370 (46659825950): all five CI jobs PASS.
- b09405d HA-only job 142682160741: CI-reported image size 1134417 bytes (binary may be padded); SHA256 2789b48cf60dca6ca5c5f843f7f02dc031920cf85f394cf2e92f5275fefed839. No opt-in upload or independent download.
- b2f4f58e74f1e036a20d1fd31f4aa785552a5370 default artifact independently verified: 1118208 bytes, SHA256 8ec1ed4bb1ef4e74767642ffa4d11bd8e0f5a110895094128168a41f95b4ae95. Scratch removed.
- 100 unstarted client cycles and 18 mock failures at cycles 1/50/100, persistent workspace 264 bytes on host. Target compile PASS; actual runtime NOT RUN.
- Proposed per-call timing and stricter callback observation edit was blocked by the tool safety system. No changes or retries. A lone BEFORE_CONNECT can leave the mailbox empty; this limitation remains open. No physical resource measurements.
- Prior evidence collection failed before SSH session establishment. Access restored at 17:24 on 2026-12-01. No production or physical changes.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46659825950

## ESP-NOW provisional offline wire format
- b3cd1f9: proposed fixed 40-byte voltage-only record with exact little-endian golden fixture, all 4001 numerical tenths values, explicit missing sentinel, exact size/reserved/version/identity validation and conservative 1-second source snapshot admission.
- Focused Host QA and full Host regression PASS. No ESP-NOW initialization/send/add-peer/register-receive call sites in application source. New target CI pending at collection.
- No radio activation, pairing, source authentication, boot admission, replay/freshness receiver, control, real delivery or physical testing. The frame format is provisional and must not be used to drive outage events. Earlier blocked MQTT timing and callback observation changes not retried.

## Offline ESP-NOW receiver and target smoke
- b3cd1f9 and 76f54d3b6274fbf73992a3c4b8918e75f893e218: all five CI jobs PASS.
- 76f54d3b6274fbf73992a3c4b8918e75f893e218 default artifact, run 46679571612: independent integrity/layout PASS, application 1118208 bytes, SHA256 ee7cfe3b31e49b859c76c24da71e4e45afca8f9c622fc833a6d5974f5b38902a; scratch removed.
- 7c24740: offline receiver bound to source/boot/peer/revision, four external gates, monotonic sequence, local receipt queue age <=1s, display age <5s, terminal revocation/rollback. Focused host QA PASS; receiver 104 bytes. No actual peer authentication, secure session establishment or persisted replay watermark.
- ad7531e: shared default-off synthetic smoke and opt-in target ELF checks; default and HA-only exclusion. YAML/shell validation and full Host QA PASS; target CI tracked separately.
- Receipt-age limits are provisional and do not establish remote measurement age. No radio activation, physical testing or control plane. Previous blocked operations not retried. No production changes.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46679571612

## ESP-NOW offline session epoch and checkpoint
- 7c24740, ad7531e and 33aa14c65e63953c417982d99363a37f04060d90: all five CI jobs PASS.
- 33aa14c65e63953c417982d99363a37f04060d90 default artifact, run 46687560430: independent integrity/layout PASS, application 1118208 bytes, SHA256 233ca33f099ad804626031074ee6ff57156770f7add1c26446b49c24a1f30b3a; scratch removed.
- a3247c8: offline one-session admission against verified scope/epoch watermark, strictly newer externally qualified epoch, exact durable receipt before binding, terminal lock on uncertain receipt. Host 48-byte owner; restart/gate/fault fixtures PASS. Shared opt-in smoke uses synthetic receipts; target CI tracked separately.
- 0b12915: proposed 44-byte PWEC checkpoint codec, Python struct/zlib independent golden fixture and all 352 single-bit corruption tests PASS.
- Full Host QA and radio call-site guard PASS. Actual durable anti-rollback storage, epoch allocation, authenticated freshness evidence, exclusive receiver ownership and radio runtime remain unqualified. CRC alone does not establish any of these. No physical or production changes; previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46687560430

## Octal PSRAM candidate board qualification
- a3247c8, 0b12915 and 3c4cbbeb57b8efd57388127b5a024b78940d03b7: all five CI jobs PASS.
- 3c4cbbeb57b8efd57388127b5a024b78940d03b7 default artifact, run 46689812864: independent integrity/layout PASS, application 1118208 bytes, SHA256 85d98c1d074e7b4b9f4aa00f63493bbdf553e195d5db286cf7e1a7ae48102c0e; scratch removed.
- Proposed ESP-NOW integrated session receiver edit was blocked by the tool safety system; HEAD/worktree unchanged, not retried. Integration and real persistent storage remain open.
- 330ebf3: independent board candidate research and host memory-pin conflict checks. Espressif GPIO guidance reserves 33–37 for S3R8 octal memory; current GEEK SD map conflicts with all five. LCD-1.47 non-touch partial community map passes only memory-pin/duplicate/range checks. Vendor wiki/product direct retrieval HTTP 403; no manufacturer schematic or physical identity verification.
- Focused board test and full Host QA PASS. No candidate hardware profile, runtime pin changes, SDK changes, radio activation, physical flash or production changes. Earlier blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46689812864
