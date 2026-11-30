# Hybrid power monitoring development QA

- cd9a6c2: paired ICMP worker target CI 46461569226 PASS.
- 1a717a7e78a896c58ca0f4d16fc3ed612466c5e8: hybrid binding target CI 46462015171 PASS. Exact downloaded artifact independently verified. Application 1092896 bytes, SHA256 34ac364ebfeec82727daf7fc172ce2cf58d72e851f1145c950ebd26dd263b87a.
- 54df8e4: hybrid profile codec and read-only NVS adapter, host/mock QA PASS including 56 single-byte corruptions.
- 52d0873: hybrid supervisor and explicit target step API, both host regression suites PASS; actual mailbox tested with synthetic driver.
- New profile/supervisor target qualification remains pending until CI is confirmed. No physical provisioning, packet transmission, actual Healthchecks, or signed release.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46461569226
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46462015171
