# Network readiness and ICMP development evidence

- f942e087240ab1664299d677805bd3a16cc4e8b5, run 46423014693: host and firmware CI PASS. Downloaded exact artifact and independently verified source, SHA256 and flash layout.
- App 1060912 bytes; SHA256 7b2fd40d245ba2d1ccd7b1d82fbd1a0709e15945186c3945b0e7291469a3e8b1.
- 283ac92: ICMP packet host QA PASS; ESP-IDF esp_ping v5.5.6 source reviewed, initial raw socket adapter selected to distinguish local errors from timeouts. First source retrieval failed with EXECUTOR_LOST; retry succeeded.
- 0267def: local subnet host QA PASS. 2e27e60: ping cadence/ownership host QA PASS. Their target CI was in progress when observed.
- No actual ICMP traffic, no physical boot, no live heartbeat, no signed release.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46423014693
