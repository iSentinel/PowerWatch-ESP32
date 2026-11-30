# Wi-Fi onboarding boundary

The pure connection policy is host-tested, not connected to an ESP-IDF radio adapter yet. No network starts in the current firmware.

- Disabled unless explicit owner configuration has been accepted and the schema is supported.
- Connect timeout 15 s. Backoff 1, 2, 4, 8, 16, 32, 60 s maximum, reset on IP acquisition.
- One active attempt; adapter must quiesce old driver events before starting the next attempt and associate events with the correct attempt identity. Host policy rejects stale identities, but ESP-IDF events alone do not carry such an identity.
- Use monotonic time, no wall clock for reconnects. Integrations wait for IP and valid time before verified TLS.
- Prefer authenticated local provisioning with proof of possession and finite enrollment window. No open persistent AP or default password.
- Credentials are local-only. No logging SSID/password, no automatic NVS erase, no remote endpoints by default.
- Verify board behavior before enabling radio and provisioning. Integration retries will be independent of Wi-Fi state.
