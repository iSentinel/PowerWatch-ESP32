# Telegram delivery development QA

- e42f659aac058eee07f63bc3c02541c7372d6100, run 46458036290: CI PASS, 64-byte record host QA.
- 0c194390f6212ea509a2e4e51aceeb8714dfeac7, run 46459155653: CI PASS and exact artifact independently verified. App 1087360 bytes; SHA256 8a2c512fb43948575b8ea6f7c606e55fe98767042e93c741592af36f6cb8e63e.
- Decoder source compiled; this artifact predates the explicit linked Telegram boot smoke.
- 97e8fed: storage-independent owner host QA PASS.
- 8ef8a73: NVS adapter mock QA, full host and pinned cJSON regression PASS. Target CI still running when checked.
- No physical NVS power-loss test, live message, real credentials, signed release or production modification.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46459155653
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46459689068
