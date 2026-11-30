# Linked HTTPS / clock target compile

- 672d4d0d2156a77491bc35a32d0d6f741196b534, run 46417895231: host, SDK NVS fixture, ESP-IDF build, artifact verification and upload PASS.
- Downloaded exact artifact and independently verified source, all checksums and flash layout.
- App: 1058176 bytes; SHA256 05d9c62cffcbdfae8a1fb281b78f5fdf3bddfbc50d900e2d65d4db244033c340; slot 0x600000.
- Linked offline smoke invokes the actual HTTPS/clock APIs with admission closed; no real handshake or physical boot performed.
- 63789a2: 13 mocked SDK transport scenario groups passed locally.
- 2d43e07: dispatcher-to-transport mock integration passed locally.
- 3b8e7c0: actual host loopback TLS fixture, seven tests passed locally.
- Latest CI may still be running; no claim of hardware qualification or signed release.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46417895231
