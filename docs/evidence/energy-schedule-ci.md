# Energy schedule QA
- d1a8722 / 303353a: host PASS; target CMake failed because network_policy is not an IDF component (runs 46580227897 / 46580343852).
- cb6ae9e fixed the private include dependency; 46581024543 target CI PASS.
- 6294843, run 46581162161: CI PASS; bounded 2026-2027 Europe/Kyiv civil time, 17925-case host zoneinfo oracle.
- 9ba0c27c42f3f5296ffe7eb350d865bff49c17ae, run 46581344926: CI PASS; 23/25-hour interval normalization. Independent diagnostic artifact integrity/layout verification PASS, application 1117216 bytes, SHA256 387e5fb0252ebb609c73817d5b1252fbc9f08af43ad4aa6d0808095133b08957. Scratch removed.
- aec4e31: Ukrainian schedule display projection, explicit UTC offset on interval end, reverse timezone round-trip tests PASS.
- 05f85df: 48-bucket rolling elapsed timeline and publication expiry, full Host QA PASS. Latest target CI pending at collection.
- The schedule path is not connected to actual provider data, LCD or report rendering. No provider address, hardware operation, live traffic, or production changes. Media HTTPS and MicroSD previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46581344926

## Schedule raster and diagnostic page
- aec4e31, 05f85df and e49e52774b60e07f00b7da10dae874d381bb7f20: target CI PASS.
- e49e52774b60e07f00b7da10dae874d381bb7f20, run 46582374144: independent diagnostic artifact integrity/layout PASS, application 1117216 bytes, SHA256 eb04812242ef2e95acf10aa7110a6b5cc76f8bd466736cb0c89478de91a7cc18. Scratch removed.
- 926adf6: independent 135x240 RGB565 renderer, 48 cells, 30 bounded bands; first full host run caught missing Cyrillic Х, corrected before commit. Full host suite and three golden screen checks PASS.
- 5abe623: default-off schedule diagnostic page and shared LCD DMA transfer, page-cycle and raster fixtures PASS. Full target CI pending at collection. Default-off and opt-in build checks configured.
- Golden RGB565 SHA256: planned cd96ed79e2173b971462a2cd3d5401842966011e8654768cfbc29ed84e9f23b2; expired f1804bd4685c80c98cccf9c9a35d322000cd0ec725c650f9f32ab4d9b8b0ae49; emergency db88227e06b1b67c6fc8221ece90ffa93cdbaec3b27f07ce769cedc1c9679a4e.
- No physical LCD/flash, live provider activation or production changes. Diagnostic page shows unavailable only; actual data path and visual acceptance pending.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46582374144

## Forecast PNG and typed YASNO day
- 926adf6, 5abe623 and 280da9125a221e8e52443c5418f4239b1ca18006: target CI PASS.
- 280da9125a221e8e52443c5418f4239b1ca18006, run 46583666273: independent diagnostic artifact integrity/layout PASS, application 1117840 bytes, SHA256 a36dfa3dadef504d787439c83434d1a4306d2829fb5656f89a94d4fcef2f45ec. Scratch removed.
- 690de15: separate forecast PNG 720x320, exact 121071 bytes, cache snapshot and 48 cells; missing Й glyph fixed before golden capture. Full host regression and three forecast goldens PASS; original voltage golden pixels unchanged.
- 182420c: community-format typed YASNO minute normalizer, offline host fixture PASS; no supported machine contract or live parser established. Target CI pending at collection.
- Forecast decoded pixel SHA256: planned db1e65fa9ddaf8198b8038df705f32bd2221e646784184ffca9715c46d7ac190; expired 0523afb41c25b9030ebe4a0477b28184b60f3a4eb4967361227610e78eb979c2; emergency ae2c71edc12240b853afea6e3307f75096fa89e4901f6eeb426091ba7de17ff0.
- No live provider, media delivery, SD access, physical device or production change. DST planned-day semantics and official API qualification remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46583666273

## Coherent YASNO batch and source profile
- 690de15, 182420c and c98c53e7a8363927d1045a9deeddf72c52ae17ee: target CI PASS.
- c98c53e7a8363927d1045a9deeddf72c52ae17ee, run 46584883693: independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 1ea5d96e7405ff0edc2914867403ff1471a9a4c7bbeeee8650b73191d77325e8. Scratch removed.
- 0451192: offline coherent 1–3-day YASNO batch/cache integration; midnight boundary, mixed cell, scope, revision mismatch, invalidation and rollback tests PASS.
- b26e368: versioned 24-byte schedule profile, canonical disabled state, 48 corruption checks and five admission gates; full Host QA PASS, including prior RGB565 and PNG goldens. New target CI pending at collection.
- Independent daily revisions and actual provider schema remain unqualified; profile does not enable polling. No live traffic, NVS writes, SD changes, hardware or production operations.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46584883693
