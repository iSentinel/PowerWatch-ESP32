# Local management QA
- 0451192, b26e368 and 5f3a6990abae7fea1070a378edc9a3eb0693aed8: target CI PASS.
- 5f3a6990abae7fea1070a378edc9a3eb0693aed8, run 46586740055: independently verified diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 619980a745f9134c78ae0cc1d94ca75f14ab4bc352674babfdb431ed7c995b10. Scratch removed.
- 0a4ad76: typed device status projection, bound fresh measurement, distinct zero/unavailable values, separate forecast and expiring service/resource snapshots; host fixture PASS.
- c9582f1: offline JSON schema 1, fixed allowlist, bounded 768-byte buffer, independent JSON decoding and full Host QA PASS. New target CI pending at collection.
- The component is not an HTTP listener or live status collector. Authentication, runtime ownership, actual UI and target qualification remain open. No credentials, actual provider calls, SD changes, physical device or production operations.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46586740055

## Offline Ukrainian dashboard and read routes
- 0a4ad76, c9582f1 and 0841e0c2bdba20a827bf3efd7ce25c30b3604038: target CI PASS.
- 0841e0c2bdba20a827bf3efd7ce25c30b3604038, run 46588882077: independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 fe6d69890efffcaef305a934bb585f2c871796068f68e5e9bf1c1a6efb04477b. Scratch removed.
- d143fd2: bounded offline HTML, Ukrainian labels, zero/unknown separation, no active/external content, independent HTML parser and sink failure fixtures PASS.
- 8ee867f: pure exact GET route/body dispatcher, all 16 admission combinations, rejection of unsupported methods and paths; full Host QA PASS. New target CI pending at collection.
- No browser visual acceptance (Node.js/Chromium absent on host), live HTTP listener, actual authentication or configuration writes. Admission flags are caller obligations. Earlier blocked Media HTTPS and MicroSD actions not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46588882077
