# Shelly Digest transport qualification

- d50cc18ab31132bf53c2af1c406a0c43b28bd7f6: run 46434146875 PASS; SHA-256 independent vector.
- 7ddcde036bff173d4d0e10fbb7e8a0d07024730c: run 46434468858 PASS, exact downloaded artifact independently checked. Application 1079136 bytes, SHA256 eae0cfe85fadcc0110746d7b5a060e608816a414da47cd5e429f34ecdd4597a8.
- 18 LAN and Digest mocked SDK scenario groups PASS with actual cJSON and OpenSSL SHA256; full host regression PASS at 7ddcde0.
- dd53b20: measurement runtime host QA PASS; target CI 46434737602 in progress at observation.
- History implementation attempted but tool execution blocked before changes; no history files or SD writes created.
- No physical boot, live authentication, meter polling, heartbeat or release.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46434468858
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46434737602
