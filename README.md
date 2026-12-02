# PowerWatch-ESP32

All-in-one ESP32-S3 power monitoring firmware. Initial target: Waveshare ESP32-S3-GEEK (16 MiB flash, 2 MiB PSRAM, ST7789V 135x240 LCD, microSD).

**Development status:** 0.1.0-dev, foundation and LCD diagnostic implementation. No live integrations, production deployment, or hardware qualification yet.

## Planned capabilities

Shelly three-phase read-only RPC, outage events, Telegram notifications and V5 PNG reports, SvitloBot, Healthchecks.io, custom heartbeat URLs, ping monitoring, local history, Web UI and authenticated OTA. Optional integrations must fail independently. MicroSD and voltage history are optional; the core monitor and notification path must work without either. The default build does not probe the SD card. Persistent voltage history is not activated yet.

## Build

Use ESP-IDF v5.5.6 in an isolated development environment.

```sh
. /path/to/esp-idf/export.sh
idf.py set-target esp32s3
idf.py build
```

Host checks (C++17, Python 3):

```sh
python3 tools/test.py
```

Do not flash over existing firmware until backup/recovery and board acceptance are complete. No credentials belong in the repository.

See [ROADMAP](ROADMAP.md), [architecture](docs/architecture.md), [board](boards/waveshare_s3_geek/README.md), [RESUME](RESUME.md).
