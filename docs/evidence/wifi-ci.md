# STA target build evidence

- 35b02eff68d53e0dcb1ed76d6aea727cfa6ac36a: CI run 46408965694 PASS; exact artifact independently verified. App 303040 bytes, SHA256 800f56f7b9b90890bd6e169adf4e2025b98837855edb037338d0100be0a7a291.
- 3114956e815305804b5c4e61207db78bf4f79061: CI run 46410904608 host and firmware PASS. Exact retained artifact independently downloaded and verified with all six checksum entries and four flash offsets. App 843488 bytes, SHA256 c83a60d6134cb96eda4f9da7e5bc6aebf554d8659b243f5188de37e68ca62946.
- SDK source inspection: esp_netif DHCP stop, start, IP reset and default Wi-Fi lifecycle handlers reviewed at v5.5.6. This does not prove runtime timing or hardware behavior.
- Fresh device does not activate STA; schema and explicit local opt-in are required. No credential writer or onboarding implementation yet. No physical board flash, no real Wi-Fi or external service traffic.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46408965694
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46410904608
