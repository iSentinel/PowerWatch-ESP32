# GEEK first hardware acceptance

Status: pending physical owner acceptance. Use only a positively identified GEEK, not another attached USB serial device.

## Before flash
1. Record physical model and revision, current firmware version if available.
2. Confirm USB serial identity by unplug/replug on the intended computer.
3. Save the current 16 MiB flash image privately, verify checksum, and confirm recovery procedure. Do not commit backups or NVS contents: they may contain Wi-Fi/API secrets.
4. Check the exact successful CI commit and firmware artifact hashes.
5. Do not enable flash encryption, secure boot, eFuse changes, or erase-all in development.

## Foundation boot acceptance
- Confirm boot without reset loop or watchdog faults.
- Confirm IDF version, flash size and PSRAM heap diagnostics; PSRAM heap is not necessarily the physical total.
- Confirm state is unknown at boot and all external integrations are disabled.
- Record serial output without secrets, free internal heap and reset reason.
- LCD/SD/Wi-Fi acceptance is a separate stage; a successful serial boot does not qualify them.

## Next hardware increment
LCD diagnostic: five horizontal bands red/green/blue/white/black with a yellow one-pixel border; photograph all edges and colors. BOOT button toggles backlight once per press after boot. Holding during boot enters ROM download mode, not the app. Then optional read-only SD probe, NVS initialization and Wi-Fi onboarding with locally entered credentials.
No live Telegram/SvitloBot/Healthchecks integration until mock tests and the specific endpoint configuration are accepted.
