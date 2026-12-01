# Optional integrations QA evidence

- 8ca06f3b107de65e4ad0edcfd714570f1366fe03, run 46616581842: all four CI jobs PASS; independently verified default diagnostic artifact integrity/layout PASS, app 1118208 bytes, SHA256 4fdf3a57b9ef67129a2c74ba00eac2956131ecf2e1a66cd4cd959602ecbc2b7c. Scratch removed.
- f331f38, run 46616135675: all four CI jobs PASS. Configuration inventory target compile confirmed.
- c66c24a: offline HA voltage discovery and state projection; three entities, ten messages, exact topic/identity, unknown versus zero, stale/future/offline input, retain policy and independent JSON fixture PASS.
- ca2275c: actual GEEK header compiled, thirteen GPIO checked, SDK defaults and partition capacity/OTA symmetry regression PASS. No hardware or GPIO changes.
- Full Host QA PASS. New target CI checked separately; no actual MQTT broker or HA instance, ESP-NOW, new board activation, production changes or physical flash.
- Prior blocked Media HTTPS, MicroSD, continuous handshake-time gate and live resource capture operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46616581842
