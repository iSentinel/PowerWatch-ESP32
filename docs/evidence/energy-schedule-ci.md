# Energy schedule QA
- d1a8722 / 303353a: host PASS; target CMake failed because network_policy is not an IDF component (runs 46580227897 / 46580343852).
- cb6ae9e fixed the private include dependency; 46581024543 target CI PASS.
- 6294843, run 46581162161: CI PASS; bounded 2026-2027 Europe/Kyiv civil time, 17925-case host zoneinfo oracle.
- 9ba0c27c42f3f5296ffe7eb350d865bff49c17ae, run 46581344926: CI PASS; 23/25-hour interval normalization. Independent diagnostic artifact integrity/layout verification PASS, application 1117216 bytes, SHA256 387e5fb0252ebb609c73817d5b1252fbc9f08af43ad4aa6d0808095133b08957. Scratch removed.
- aec4e31: Ukrainian schedule display projection, explicit UTC offset on interval end, reverse timezone round-trip tests PASS.
- 05f85df: 48-bucket rolling elapsed timeline and publication expiry, full Host QA PASS. Latest target CI pending at collection.
- The schedule path is not connected to actual provider data, LCD or report rendering. No provider address, hardware operation, live traffic, or production changes. Media HTTPS and MicroSD previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46581344926
