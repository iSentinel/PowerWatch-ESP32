# Ping worker and Shelly decoder build evidence

- 7bf2f644401f6869d3e336137956796e8e5158eb, run 46424627035: host and firmware CI PASS; independently downloaded exact artifact verified. Application 1063184 bytes, SHA256 bfc37aa47513c612f710f740db5185c3989f725f1372c0bf7cc2dbfcc47b9a1a.
- 2043cd551720bd35f017ccaf95f0ab2eda976b07, run 46425017204: host and firmware CI PASS; independently downloaded exact artifact verified. Application 1073872 bytes, SHA256 5432f0d7aa4701a0f6816601bc00e4432452b75171213620748a2fd4e180b33b.
- SDK cJSON submodule b2890c8d76bbb64e710585ebc0a917196b9c67e7; local host tests against actual sources: cJSON.c SHA256 607e756460fa0de37d20a7a9181f2de29c97bfb7ce5a0e6c2f548243836cd852; cJSON.h SHA256 25b0145150d500498e4d209cec69c18c42cf818bffcc54690be3b895a2a16dee.
- 69bd53e: outage debounce and baseline host QA PASS.
- a14d437: fixed read-only Shelly transport, 12 mocked SDK scenario groups and full host regression PASS.
- No physical boot, actual ICMP or Shelly request, live heartbeat, or signed release. Transport target CI in progress at initial observation.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46424627035
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46425017204
