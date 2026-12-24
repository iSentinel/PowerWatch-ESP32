# Architecture and decisions

Use native ESP-IDF with C++17 domain modules and FreeRTOS boundaries. ESPHome is a useful behavioral reference, but native IDF gives direct control over RAM budgets, SD writes, TLS scheduling and streaming PNG. Start with the supported v5.5.6 tag; do not silently follow latest.

## Move to ESPHome (decision, 2026-12-24)
The owner chose ESPHome as the new base, always on a recent version. It
replaces our own Wi-Fi, clock, update, web page and screen driver code. The
Shelly, outage and Telegram modules stay in `components/` and are compiled
into both firmwares, because ESPHome has no Digest login and no protection
against duplicate messages. The native firmware is kept until the ESPHome
one is accepted on a real board. The text above describes the native one.
See `esphome/README.md`.

## Separation
- Board profile: pins, display, storage, memory and transport capabilities.
- Domain core: explicit observation validity, freshness and outage classification; later debouncing and persistence.
- Adapters: Shelly RPC (read only), Telegram, SvitloBot, Healthchecks, Custom URL, ICMP.
- Single bounded network scheduler: timeouts, per-service backoff, bounded queues, independent failure status.
- Storage: bounded append-only journal on SD, CRC and recovery; NVS for small configuration and delivery checkpoints.
- Rendering: row/tile output, indexed PNG, SD spooling; no RGB888 full-screen report buffer on GEEK.
- UI: status on LCD; authenticated local management; no secret leakage.
- OTA: dual slots reserved; signing and rollback qualification later, no OTA endpoint now.

## Power semantics
Distinguish confirmed mains absence from stale or unavailable Shelly readings, Internet failure and ESP32 failure. An absent response is never a zero-voltage sample. A valid independent measurement source may confirm loss; all three valid low readings can be classified as absent under an explicit threshold. Partial phase loss is distinct. The initial classifier is not a complete outage engine and does not send notifications.

Healthchecks device heartbeat represents device health, not mains. SvitloBot integration disabled by default; verify service rules before enabling UPS-backed operation. Never send heartbeat on behalf of a separate production device or share its Telegram writer identity. All real endpoints and credentials must be configured locally later. No control of Shelly relays.

## Power supply of the board (decision, 2026-12-14)
The board, the Wi-Fi router and the Shelly network path run from a UPS or
a powerbank with pass-through charging. The board stays online during an
outage and reports its start and end live. Without backup power the board
would switch off together with the mains and could report nothing until
the supply returns, so that mode is not supported for now.

Consequences: an outage is detected from Shelly readings while the board
keeps running; a boot is never treated as proof of an outage. The reset
cause is still logged at boot (`docs/reliability.md`), so an unexpected
power loss of the board itself (empty UPS) is visible in the log.

## References and licensing
- Waveshare GEEK documentation: https://docs.waveshare.com/ESP32-S3-GEEK
- Board V1.1 schematic: https://files.waveshare.com/wiki/ESP32-S3-GEEK/ESP32-S3-GEEK-Schematic1.pdf
- ESP-IDF: https://github.com/espressif/esp-idf/tree/v5.5.6
- SvitloBot behavioral reference: https://github.com/andrewjswan/svitlobot (GPL-3.0).
- Existing Shelly Voltage Telegram: behavior and acceptance reference; no copied server source in this baseline.
No upstream GPL implementation code is imported; hardware facts are independently verified against the vendor schematic. Project license selection remains with the owner.
