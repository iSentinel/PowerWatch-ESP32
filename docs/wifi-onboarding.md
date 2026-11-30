# Wi-Fi onboarding boundary

The pure connection policy is host-tested; the new ESP-IDF STA adapter requires target CI and physical qualification. No network starts on fresh firmware. The read-only pw_wifi namespace now accepts only one versioned 99-byte profile blob plus the global supported schema. Previous multi-key development format is intentionally rejected. A local-only offline generator is provided; no device-side provisioning writer yet.

- Disabled unless explicit owner configuration has been accepted and the schema is supported.
- Connect timeout 15 s. Backoff 1, 2, 4, 8, 16, 32, 60 s maximum, reset on IP acquisition.
- One active attempt; driver STOP/START acknowledgements and explicit DHCP/IP reset; poll current association and netif address, not asynchronous IP events. Hardware testing must confirm DHCP and stop ordering. Any uncertain driver lifecycle fails closed.
- Use monotonic time, no wall clock for reconnects. Integrations wait for IP and valid time before verified TLS.
- Prefer authenticated local provisioning with proof of possession and finite enrollment window. No open persistent AP or default password.
- Credentials are local-only. No logging SSID/password, no automatic NVS erase, no remote endpoints by default.
- Verify board behavior before enabling radio and provisioning. Integration retries will be independent of Wi-Fi state.

## Initial laboratory provisioning

Run on a trusted local computer, never the public CI runner with real credentials:

```sh
python3 tools/provision_wifi.py --idf-path /path/to/esp-idf --output /private/new-directory
```

SSID and password are prompted without echo; no credentials in command-line arguments. Output is an **unencrypted** private NVS partition image (24 KiB), not a firmware release artifact. Its creation does not activate Wi-Fi or access a device. Never upload or commit it. Filesystem permissions are not encryption. The generator is intended only for a fresh, backed-up board; it would replace the entire NVS partition if flashed, so no flash command is provided here. Future on-device authenticated provisioning must preserve existing settings and commit the single profile blob atomically. No AP, remote provisioning, automatic erase, or real credentials in CI.
