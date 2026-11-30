# Hybrid power monitoring development QA

- cd9a6c2: paired ICMP worker target CI 46461569226 PASS.
- 1a717a7e78a896c58ca0f4d16fc3ed612466c5e8: hybrid binding target CI 46462015171 PASS. Exact downloaded artifact independently verified. Application 1092896 bytes, SHA256 34ac364ebfeec82727daf7fc172ce2cf58d72e851f1145c950ebd26dd263b87a.
- 54df8e4: hybrid profile codec and read-only NVS adapter, host/mock QA PASS including 56 single-byte corruptions.
- 52d0873: hybrid supervisor and explicit target step API, both host regression suites PASS; actual mailbox tested with synthetic driver.
- New profile/supervisor target qualification remains pending until CI is confirmed. No physical provisioning, packet transmission, actual Healthchecks, or signed release.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46461569226
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46462015171

## Profile, supervisor and provisioning
- 54df8e4, run 46462644970: target CI PASS.
- 52d0873b0afe2c5c9aa429dab0cf45a435454d90, run 46462978107: target CI PASS; exact artifact independently verified. Application 1094160 bytes; SHA256 f80e3221fd48b5e3c5ead0c31eb345a893f78caef9ed1c9d65396d8912f25b8f.
- f8525d4: combined offline provisioning, Python/C++ binary compatibility and host regression PASS.
- 4b9fe95: six-state Ukrainian LCD and hybrid evidence projection host regression PASS.
- No real credentials, board flash, ICMP or Healthchecks traffic. Actual configured task startup and hardware qualification remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46462978107

## Local monitor development admission
- f8525d4, 4b9fe95 and 9d25b1a: target CI PASS.
- cbaf1748ae7af67a43f029a72d6391caa94480b0, run 46508875124: host, real SDK combined NVS fixture and target CI PASS; exact artifact independently verified. Application 1095904 bytes; SHA256 3c3795b1a7f48ea26f6875d39ae60788abc95bafed2f8ef268a53a0aebeaa59a. Temporary downloaded verification copy removed after evidence collection.
- d713ff4: local lifecycle/default-off main-loop and LCD wiring, host QA PASS. Target CI pending at evidence collection.
- No board flash, live credentials, actual probes or remote signals.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46508875124

## Dual configuration and external lifecycle
- cb9e120e70cf2f9ee84f6195120ce2ea277baa41, run 46509626033: host, firmware and local-hybrid-compile all PASS. Default diagnostic artifact independently verified, application 1096672 bytes, SHA256 38ca4bc9798aea87601adcac195990fa75dc6de9d796612e63b9c0a15a7fc096. Opt-in job compile-only; no separate binary artifact or hardware acceptance claimed.
- 31768e2: external power-check lifecycle and live admission/cancel/drain host regression PASS.
- b5e2136: dequeue-time network/clock recheck, hardware acceptance matrix HYB-01..09 and HC-01..07, pinned cJSON regression PASS.
- New target CI pending at evidence collection. External time trust and physical TLS qualification open. No live endpoints or device flash.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46509626033
