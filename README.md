# PowerWatch-ESP32

All-in-one ESP32-S3 power monitoring firmware, the on-device companion
of [Shelly Voltage Telegram](https://github.com/iSentinel/shelly-voltage-telegram).
Initial target: Waveshare ESP32-S3-GEEK (16 MiB flash, 2 MiB PSRAM,
ST7789V 135x240 LCD, microSD).

**Development status:** `0.1.0-dev`. Most features are written and
checked on a development computer (host tests) and compiled for the
ESP32-S3 in CI. Nothing has been accepted on real hardware yet, and no
live integration is switched on.

## What exists today

Status words: **host-tested** = checked by host tests on a computer;
**compiled** = builds for the ESP32-S3 in CI but has not run on a
board; **planned** = not written yet.

| Area | Component | Status |
|---|---|---|
| Measurements, outage logic, RAM voltage history | `power_core` | host-tested, compiled |
| LCD screens, buttons, SD/NVS probes | `board_geek` | host-tested, compiled |
| Wi-Fi station, onboarding policy | `wifi_station`, `network_policy` | host-tested, compiled |
| Shelly read-only RPC (Digest) | `shelly_rpc` | host-tested, compiled |
| Telegram text and V5 PNG reports | `telegram_policy`, `report_graphics` | host-tested, compiled |
| Healthchecks, custom heartbeat URLs, ping | `integration_policy`, `integration_runtime`, `icmp_probe`, `https_transport` | host-tested, compiled |
| Energy schedules (YASNO) | `energy_schedule` | host-tested, compiled |
| Local status page, JSON and CSV | `local_management` | host-tested, compiled |
| Home Assistant (MQTT), ESP-NOW | `ha_projection`, `espnow_projection` | host-tested, compiled (off by default) |
| Settings storage, clock | `settings`, `clock_service` | host-tested, compiled |
| OTA manifest, signature and boot-rollback rules | `tools/ota_*.py` | host-tested (offline tools only) |
| Authenticated Web UI, on-device OTA, SvitloBot | — | planned |

The detailed checklist is in [ROADMAP](ROADMAP.md); test evidence is in
[RESUME](RESUME.md) and [docs/evidence](docs/evidence).

## ESPHome version

The project is moving to ESPHome. The new firmware for the GEEK and
LCD-1.47 boards is in [esphome](esphome/README.md): it shares the tested
Shelly and Telegram code with the native firmware described here. The
native firmware stays until the new one is accepted on a real board.

## Build

Use ESP-IDF v5.5.6 in an isolated development environment.

```sh
. /path/to/esp-idf/export.sh
idf.py set-target esp32s3
idf.py build
```

## Tests and checks

Host tests need a C++17 compiler, Python 3 and OpenSSL development
libraries:

```sh
python3 tools/test.py              # all host checks
python3 tools/test.py --list       # list check names
python3 tools/test.py --only button_test
```

Each check is one entry in `tools/host_tests.py`; add a new test there.
Tests that need the cJSON source from ESP-IDF run with
`python3 tools/test_shelly.py --cjson-dir "$IDF_PATH/components/json/cJSON"`.

Python code style (Ruff 0.14.2, PEP 8, functions of 40 lines at most):

```sh
tools/quality.sh
```

Format new C++ code with `clang-format` (rules in `.clang-format`).

## Safety

Do not flash over existing firmware until backup/recovery and board
acceptance are complete. No credentials belong in the repository.

See [ROADMAP](ROADMAP.md), [architecture](docs/architecture.md),
[reliability](docs/reliability.md),
[Telegram](docs/telegram-policy.md),
[board](boards/waveshare_s3_geek/README.md), [RESUME](RESUME.md).

## License

[MIT](LICENSE)
