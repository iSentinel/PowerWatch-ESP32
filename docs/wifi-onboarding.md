# Wi-Fi onboarding boundary

The pure connection policy is host-tested; the new ESP-IDF STA adapter requires target CI and physical qualification. No network starts on fresh firmware. The read-only local NVS namespace pw_wifi requires enabled=1, ssid and password plus the supported global schema. No writer or provisioning interface exists yet; do not manually seed secrets into public files.

- Disabled unless explicit owner configuration has been accepted and the schema is supported.
- Connect timeout 15 s. Backoff 1, 2, 4, 8, 16, 32, 60 s maximum, reset on IP acquisition.
- One active attempt; driver STOP/START acknowledgements and explicit DHCP/IP reset; poll current association and netif address, not asynchronous IP events. Hardware testing must confirm DHCP and stop ordering. Any uncertain driver lifecycle fails closed.
- Use monotonic time, no wall clock for reconnects. Integrations wait for IP and valid time before verified TLS.
- Prefer authenticated local provisioning with proof of possession and finite enrollment window. No open persistent AP or default password.
- Credentials are local-only. No logging SSID/password, no automatic NVS erase, no remote endpoints by default.
- Verify board behavior before enabling radio and provisioning. Integration retries will be independent of Wi-Fi state.
