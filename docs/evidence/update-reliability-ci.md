# Update reliability evidence

2026-12-01:

- 330ebf3 and 9d2b03e: all five CI jobs PASS (46707881073 and 46708239832).
- 9d2b03ebca5b81ed437dbfd08451577603476a7a default QA artifact independently verified against the new checks. Application SHA256 abfbe3d02485676241bc74640585f7b8fe8c020c115583cd5b553c79959ebaad, 1118208 bytes. Actual partition binary 3072 bytes, six reviewed records, legacy MD5 and FF padding; OTA initial data 8192 erased bytes. Temporary copies removed.
- 1803cb7: exact unsigned GEEK binary partition-table verification, independent fixture, mismatch/MD5/padding/length tests even with recalculated outer hashes.
- 3324333: strict initial metadata, DIO/16MB/80m settings and write arguments, duplicate JSON rejection. 13 focused test groups PASS; full Host QA PASS. New target CI tracked separately.
- The verifier is for the existing unsigned initial-flash QA package, not a signed OTA verifier. No flash, bootloader, secure boot, eFuse, OTA selection, network or production changes. Previous blocked operations not retried.

https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46708239832
