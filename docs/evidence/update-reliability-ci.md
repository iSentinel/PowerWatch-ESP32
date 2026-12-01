# Update reliability evidence

2026-12-01:

- 330ebf3 and 9d2b03e: all five CI jobs PASS (46707881073 and 46708239832).
- 9d2b03ebca5b81ed437dbfd08451577603476a7a default QA artifact independently verified against the new checks. Application SHA256 abfbe3d02485676241bc74640585f7b8fe8c020c115583cd5b553c79959ebaad, 1118208 bytes. Actual partition binary 3072 bytes, six reviewed records, legacy MD5 and FF padding; OTA initial data 8192 erased bytes. Temporary copies removed.
- 1803cb7: exact unsigned GEEK binary partition-table verification, independent fixture, mismatch/MD5/padding/length tests even with recalculated outer hashes.
- 3324333: strict initial metadata, DIO/16MB/80m settings and write arguments, duplicate JSON rejection. 13 focused test groups PASS; full Host QA PASS. New target CI tracked separately.
- The verifier is for the existing unsigned initial-flash QA package, not a signed OTA verifier. No flash, bootloader, secure boot, eFuse, OTA selection, network or production changes. Previous blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46708239832

## Canonical candidate manifest and host signature inspection
- 1803cb7, 3324333 and ee9165ec391e738a1231610fcde0c09caad1d8c0: all five CI jobs PASS.
- ee9165ec391e738a1231610fcde0c09caad1d8c0 default artifact, run 46711960380: independent enhanced integrity/layout PASS, application 1118208 bytes, SHA256 9c59de12445b9fe1f77446dd31a84ac354fd3264dd8fce84e37e9bc218597b43; scratch removed.
- e85d4f1: candidate exact canonical ASCII app-only JSON, board/profile/type binding, bounded version/uint64 sequence/image length, source and image/layout hashes, strict increase in both version and sequence. Ten host fixture groups PASS.
- 386fe5c: real OpenSSL Ed25519 host verification with explicit external key pin, domain separation, canonical 44-byte public key encoding and exact 64-byte signature. Seven ephemeral-key fixture groups and full Host QA PASS. No fixture private keys committed; temporary directories removed. Target CI tracked separately.
- The current project version remains 0.1.0-dev. No actual firmware release signed or generated. Host checks require independently trusted inputs, and do not establish ESP32 verification, boot authenticity, durable anti-downgrade policy or OTA. No production/device changes, previous blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46711960380

## Pinned SDK signature capability and boot reconciliation
- 11e8499/386fe5c/e85d4f1 all five CI PASS.
- 6332dfbbed737a65be3a425e61322abb37e5316c, run 46739297963: all five CI jobs PASS. Default artifact independently verified: 1118208 bytes, SHA256 e5b435a4f7b424d8a5bfef269d6f67ca8cc96840bb0f30239160bd399674cd1c; scratch removed.
- Native job 142971701308: source 2b96dd8eebe880f304c69976b3c2fa0c5100cbb6, mbedTLS 3.6.7, P-256/SHA256 OpenSSL interoperability 7 cases PASS; Ed25519 PSA import status -135 (invalid argument). Effective target ECDSA/P256 config checks PASS; no target signature execution. P-256 preliminary candidate, v1 Ed25519 host profile unchanged.
- Actual pinned app_update/esp_ota_ops.c and bootloader_support/src/bootloader_utility.c reviewed; rollback-enabled NEW becomes PENDING_VERIFY, unconfirmed next boot becomes ABORTED. First guessed Kconfig path returned 404; correct components/bootloader/Kconfig.app_rollback verified default n for rollback and anti-rollback. No config changes.
- 728e608: seven synthetic boot reconciliation groups, distinct durable approval/mark-valid/commit-floor intents and rollback/uncertain-state decisions. Focused and full Host QA PASS; target CI tracked separately. No actual journal, device read/write, production key, secure boot, eFuse or OTA changes. Previous blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46739297963
