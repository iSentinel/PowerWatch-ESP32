# Resume

Current baseline: 0.1.0-dev, foundation. Start with the exact Git HEAD and CI status.
Host tests: `python3 tools/test.py`.
Firmware build: ESP-IDF v5.5.6, esp32s3, 16 MiB flash, quad PSRAM.
Next: confirm firmware CI, then implement LCD/button/SD drivers and safe serial acceptance.
Do not flash, publish a release, enable external heartbeats, or touch the existing server without the applicable acceptance step.
