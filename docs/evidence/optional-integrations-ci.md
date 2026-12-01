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
