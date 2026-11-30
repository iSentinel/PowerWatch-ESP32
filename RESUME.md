# Resume

Current baseline: 0.1.0-dev, foundation. Start with the exact Git HEAD and CI status.
Host tests: `python3 tools/test.py`.
Firmware build: ESP-IDF v5.5.6, esp32s3, 16 MiB flash, quad PSRAM.
Foundation target compile PASS at 6d667ea. LCD diagnostic and button implementation staged; confirm current CI and retained artifact, then safe serial/display/SD/NVS acceptance and Wi-Fi work. SD metadata and NVS schema probes implemented without auto-format or auto-erase.
Do not flash, publish a release, enable external heartbeats, or touch the existing server without the applicable acceptance step.
