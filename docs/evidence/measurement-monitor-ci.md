# Measurement worker and LCD monitor development evidence

- dd53b2063ee728e1c05c87d2e009920e6d300363, run 46434737602: host and firmware CI PASS. Independently downloaded exact artifact verified for commit, checksums and flash layout. App 1081168 bytes; SHA256 9c6fffc57feaf31ae268b65ad12a5e7e5777971e7ebc939b8f0c2fa4a9d51733.
- 0c1791ad55ce1221e675141685655ac80a812b34, run 46438122386: host and target CI PASS. Latest volatile supply-event sequence and continuity regressions.
- 5476e80: host monitor-model QA PASS.
- 46b9b85: host LCD stripe renderer QA PASS; all 30 bands, bounds checks and guard words. Full host regression PASS. Model and renderer target CI in progress at observation.
- Existing boot color pattern preserved. Monitor renderer has an explicit API but is not invoked automatically. No hardware display, live Shelly or SD writes tested. Prior history implementation blocker remains open.
- QA artifacts are not signed releases.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46434737602
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46438122386
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46438703848

Target CI 46438413268 FAILED: Xtensa GCC -Werror=format-truncation at monitor voltage snprintf. Fixed with bounded digit formatting, no warning suppression; boundary tests added. Corrected target CI pending.

## Corrected monitor and Ukrainian build
- f0ea75cf95df72fe7fde6a12e6dfc2861fea7b6f, run 46439059609: host and firmware CI PASS, independent artifact verification PASS. App 1082352 bytes, SHA256 0e8691f8497836bcfba4dd4695835c45ae0e55e1f5b0d7d171f9195d213b6ea0.
- 7d82984c08c206e6ac59251ce50b8bebf71fdaf6, run 46448274496: host and firmware CI PASS.
- 456da8a64ab2140bad5937c0942e21ab42f9546b, run 46448455319: host and firmware CI PASS; exact artifact downloaded and independently verified. App 1086896 bytes, SHA256 c249f294ce48fb8d1ae60b8f72a5d3da25484c98480d003fbe2445314d8b4f6b.
- Historical failed runs retained; fixed Xtensa formatter without warning suppression. No physical LCD execution or live integration.
- QA artifact integrity is not a signature or hardware acceptance.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46448455319
