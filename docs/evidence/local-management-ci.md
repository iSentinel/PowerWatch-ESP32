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

## Snapshot ownership and offline response framing
- d143fd2, 8ee867f and b6f4f1c82fe3ea83691724bd5ac5763eb2ec3158: target CI PASS.
- b6f4f1c82fe3ea83691724bd5ac5763eb2ec3158, run 46589796799: independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 c595c529a5adf248f6e7ebed5b2cf47f1024680fcc61bb66171ca60945058b09. Scratch removed.
- fd97382: nonblocking by-value snapshot, one-second capture TTL, invalidation, publisher rollback latch and 20000 concurrent publications with two reader threads; host PASS.
- d5509df: bounded offline response workspace, snapshot admission, exact length, restrictive headers, seven independent response fixtures; full Host QA PASS.
- Actual authentication, TLS listener, secure peer identification, runtime collection, transport deadlines and physical resource qualification remain open. Capture TTL adds to source age; contended invalidation must be retried. No live server, credentials, hardware or production changes.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46589796799

## Read session and single-response exchange
- fd97382, d5509df and 4c56db374dc4cefaee3b25cc5c1683471d17b2ef: target CI PASS.
- 4c56db374dc4cefaee3b25cc5c1683471d17b2ef, run 46591426276: independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 2187746758fc00ea2e0bf3e39ecc2008ddc2106db64d0c964e5cf7119ef4f440. Scratch removed.
- 48f19db: one-request connection authorization lifecycle, exact connection/principal/policy revision, five-second lifetime, revocation and monotonic rollback; host fixture PASS.
- 94ef926: synchronous mock exchange, fresh response preparation, bounded 512-byte writes, revalidation before/after writes, cooperative 250ms successful-response budget, workspace reset; full Host QA PASS.
- Initial mTLS reader-role qualification candidate is not implemented authentication. No actual certificates, credentials, TLS listener, request parser, socket cleanup or real deadline guarantees. New target CI pending at collection. No physical or production changes.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46591426276

## Read request and host mTLS
- 48f19db, 94ef926 and 59ab267a2820cceebd20b6e2221e14958b1ae229: target CI PASS.
- 59ab267a2820cceebd20b6e2221e14958b1ae229, run 46592217536: independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 e596ef9afe7d45d3738dbdbf26190412f04003b192260788e30fe090c66a344e. Scratch removed.
- 30f51ae: complete-frame HTTP/1.1 GET subset, exact authority, 4096-byte cap and bounded unique headers; malformed/framing/bounds fixtures PASS.
- 84a892e: seven isolated real host TLS MemoryBIO scenarios; exact DER leaf fingerprint distinguishes trusted but unlisted client, including same CN. Disposable synthetic certificates removed. Full Host QA PASS.
- No real ESP-IDF TLS adapter, listener, socket, credentials, production changes or physical flash. Target CI for new commits checked separately. Parser is complete-frame only; actual framing/accumulation and authority qualification remain open.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46592217536

## Request accumulation and mock connection
- 30f51ae, 84a892e and 32212e0353e26aab143e659381ac166c281900c4: CI PASS.
- 32212e0353e26aab143e659381ac166c281900c4, run 46593567387: independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 f4164626c5fbaa17592caefa520a0778ec63b03531678e4a557a303259df6951. Scratch removed.
- 2c2dae4: 4096-byte single-use request accumulator, 71 split positions, bytewise reads, malformed/trailing/capacity rejection; host PASS.
- 2b995a1: mock connection with 512-byte reads, one-second cooperative request budget, ready-session revalidation, strict typed target, one response and mandatory close callback. Host integration and full Host QA PASS.
- Actual TLS/socket read, write and close behavior, mbedTLS qualification and target resources remain open. A later request is not processed; trailing bytes not yet read cannot be proven absent. Caller must exclusively supply fresh workspaces, no throwing driver, and actual transport deadlines. New target CI pending at collection. No hardware or production change.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46593567387

## Target compile/link preparation
- 2c2dae4, 2b995a1, 49f151d: CI PASS.
- 49f151dff94ccaba15fd3f93314b2441b09f3b29, run 46596189885: independent diagnostic artifact integrity/layout PASS; app 1118208 bytes, SHA256 192f20203330777487ee0b6f396ad67a88abca2902093793cfb2a0900034db4f. Scratch removed.
- 2b6c5c0: default-off target QA probe and ELF checks published; target CI 46596794218 pending at collection.
- Shared workspace host size regression: request 4112, response 4888, snapshot 104, session 56, aggregate 9104 bytes, 10240-byte cap. Host fixture PASS. No measured target peak resource result, TLS handshake, listener or physical flash.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46596189885

## Target link, connection ownership and reader evidence
- 2b6c5c0 and f8edac6: target CI PASS (46596794218 / 46596976425). f8edac6 opt-in ELF workspace 9088 bytes; total image size 1142029 bytes, DIRAM 140823/341760, IRAM 16384/16384. Default build excludes QA entry. Not a measured TLS heap result.
- 0020a522487d42894f5047c49df6b47e971eb192, run 46599799996: target CI PASS; target ELF workspace 9096 bytes; independent diagnostic artifact integrity/layout PASS, app 1118208 bytes, SHA256 57123a44740d0742eb6ffc239df05af81d6a7620700fcaae8070569f7e873616. Scratch removed.
- 0020a52: exclusive reusable connection slot, persistent snapshot, confirmed-close reuse, abandonment and failure latch; host aggregate 9120 bytes, limit 10240.
- 7420ef6: mbedTLS peer verification-result/DER extraction and exact SHA256 reader pin, host SDK mock with real OpenSSL SHA256 PASS; first fixture compile error and host libcrypto linker alias issue corrected. Full Host QA PASS. New target CI pending at collection.
- Target compile/link does not prove real mTLS handshake, provisioning, resumption prevention, revocation, heap, stack or actual socket closure. No production, actual listener or physical flash.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46599799996

## Qualified time admission
- 7420ef6 and 7d591a1ada27fc93f7ce7593297c11e8f947bc58: CI PASS. Opt-in ELF reader symbol present, workspace 9096 bytes, total image 1142881 bytes.
- 7d591a1ada27fc93f7ce7593297c11e8f947bc58, run 46600492808: independent diagnostic artifact integrity/layout PASS; app 1118208 bytes, SHA256 3334a20aae9a4074d49c2f7b26065d85f47e8cd5750841a8c5068e81eb78a141. Scratch removed.
- 7cf5b4b: boot-local qualified time policy, externally verified and authorized scope, sequence, same monotonic instant, uncertainty, expiry, replay, drift and rollback fixture PASS.
- aa11644: mbedTLS reader requires a fresh QualifiedTime lease instead of trusted_time Boolean. Invalid/expired/revoked/no evidence denies before SDK certificate calls. Host integration and full Host QA PASS; new target CI checked separately.
- Local SDK/mbedTLS library absent on Proxmox; no package changes made. No authenticated source, signature verifier, system-time adjustment, actual mbedTLS handshake, live server, production or physical change. Source qualification and continuous handshake-time verification remain open. Clock thresholds are provisional.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46600492808

## Native SDK mbedTLS qualification
- f14a061, aa11644, 7cf5b4b: CI PASS.
- f14a061, run 46602957909: independent artifact integrity/layout PASS, 1118208 bytes SHA256 d2917eed6260e7317c6261e2dee730c6bc7128d0587d898bfa55584608f3714a; scratch removed.
- c548b7d08a32dd695dcfb8bda8e81dfc54b773b1, run 46608243738: all four jobs PASS (host, firmware, local-hybrid-compile, native-mbedtls). Native library source commit 2b96dd8eebe880f304c69976b3c2fa0c5100cbb6, version 3.6.7; native static libraries built and seven actual TLS memory handshakes with production reader extraction, exact leaf and expiry PASS.
- c548b7d08a32dd695dcfb8bda8e81dfc54b773b1: independent default diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 b67ee7222815769e3c8acbbc99abb0bcbc319805899813def3e106e471f481e8. Temporary download and CI log removed.
- Native default configuration, not target ESP32 port execution. Test time authority and certificates are synthetic. No listener, production credentials, physical flash, real authenticated time source or target peak-resource result.
- Subsequent proposed continuous handshake-time gate operation was blocked by the tool safety system; no files or commit from that operation were created, confirmed by clean working tree and unchanged HEAD. Not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46608243738

## Offline CSV and resource diagnostics
- 7bc8205f09e35a6ea439e387ba50d5a9cc82501c, run 46609127458: all four CI jobs PASS. Independent diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 7ac966dd10d6d676e228e2f6f97d8400414cdb1aed23bc040e8f98e1b98ffbcf. Scratch removed.
- dece39d: offline schema 1 snapshot CSV, sixteen columns, CRLF, 768-byte buffer and exact JSON parity; corrected invalid forecast end rendering. Host parser/capacity QA PASS.
- f1fe7be: common resource freshness and bounds in projection and HTML/JSON/CSV, Ukrainian age and largest-block share. Host fixtures PASS.
- Additional stale/future resource CSV and zero-free/stale dashboard fixtures; eight CSV cases and full Host QA PASS. No schema change, actual export route, history, MicroSD access, live resource collector, or hardware change.
- New target CI recorded separately. Previously blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46609127458

## Non-secret configuration inventory
- f4e86b41260ccfeac3e700534922015cef7d5fb8, run 46614276816: all CI jobs PASS. Independent default diagnostic artifact integrity/layout PASS, application 1118208 bytes, SHA256 f4137223bb9c41f71b0a4d73db2b31d85a449aa7dec309fb9b1b65683abd9ef8. Scratch removed.
- f331f38, run 46616135675: focused configuration JSON fixture PASS, CI host regression and native-mbedtls jobs PASS at collection; firmware and local-hybrid-compile pending at collection.
- Five fixed service entries, separate intent/profile state, 60-second observation age, invalid and unavailable evidence rendered unknown as appropriate. No actual configuration reader/writer, credential inputs, listener or runtime service activation.
- The subsequent proposed resource capture integration operation was blocked by the tool safety system. No partial changes or new files were found; unchanged HEAD and clean tree confirmed. Not retried. Existing resource projection/rendering remains intact.
- No production or physical changes. Previously blocked stages not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46614276816
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46616135675
