# GEEK first hardware acceptance

Status: pending physical owner acceptance. Use only a positively identified GEEK, not another attached USB serial device.

## Before flash
1. Record physical model and revision, current firmware version if available.
2. Confirm USB serial identity by unplug/replug on the intended computer.
3. Save the current 16 MiB flash image privately, verify checksum, and confirm recovery procedure. Do not commit backups or NVS contents: they may contain Wi-Fi/API secrets.
4. Download the exact successful GitHub Actions QA artifact. From the repository, run `python3 tools/verify_qa_firmware.py /path/to/extracted-artifact --commit <full-40-character-sha>`. This validates hashes and flash layout, not cryptographic signing. Confirm the commit against the trusted GitHub run.
5. Do not enable flash encryption, secure boot, eFuse changes, or erase-all in development.

## Foundation boot acceptance
- Confirm boot without reset loop or watchdog faults.
- Confirm IDF version, flash size and PSRAM heap diagnostics; PSRAM heap is not necessarily the physical total.
- Confirm state is unknown at boot and all external integrations are disabled.
- Record serial output without secrets, free internal heap and reset reason.
- LCD/SD/Wi-Fi acceptance is a separate stage; a successful serial boot does not qualify them.

## Next hardware increment
LCD diagnostic: five horizontal bands red/green/blue/white/black with a yellow one-pixel border; photograph all edges and colors. BOOT button toggles backlight once per press after boot. Holding during boot enters ROM download mode, not the app. SD metadata probe (no filesystem mount, format or block writes): first test with no card, then a spare card; reboot between tests. NVS initialization may write internal metadata, but no erase or settings write is requested. Check fresh/unconfigured and error diagnostics. Wi-Fi onboarding is a later stage.
No live Telegram/SvitloBot/Healthchecks integration until mock tests and the specific endpoint configuration are accepted.
