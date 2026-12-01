# Update reliability qualification (0.9.0)

The existing default QA build is unsigned. Hashes, source labels and
flash metadata are not release authentication. Do not use QA images as
signed OTA releases or change eFuses/secure boot settings in development.

## Binary layout gate

The verifier now compares the actual unsigned GEEK partition binary to
the reviewed six records, including types, subtypes, offsets, lengths,
canonical labels and zero flags. ESP-IDF v5.5.6's partition generator
uses 32-byte little-endian entries, an MD5 record (eb eb plus 14 ff
bytes and the digest of the preceding records), and ff padding to
0xc00 bytes. The original CI artifact confirmed this exact format.

Source:
https://github.com/espressif/esp-idf/blob/v5.5.6/components/partition_table/gen_esp32part.py

This is intentionally a narrow check for the existing unsigned GEEK
QA layout. A signed table or different board requires an explicitly
reviewed verifier and separate profile; it must not be silently
accepted. The MD5 is a legacy integrity field, not authentication.
Both application slots remain 6 MiB. No bootloader or device is modified.

## Remaining gates

- Define independent release identity, trusted signing key ownership,
  image compatibility and version/downgrade policy.
- Qualify candidate image authenticity before selection; distinguish
  app-only OTA from a full recovery/initial flash package.
- Qualify inactive-slot writing, completed image readback and selection,
  pending boot validation, bounded self-test and rollback.
- Test power interruption at each stage, corrupted metadata/images,
  wrong board, unavailable network, failed self-test and recovery.
- Establish owner-approved hardware identity and private recovery
  backup before any physical update. No actual update has been run.


## Initial-flash metadata gate

The reviewed unsigned initial-flash package must contain exactly 8192
erased (ff) bytes in ota_data_initial.bin, covering both metadata sectors.
The verifier rejects incompatible flash settings or write_flash_args
and duplicate JSON keys, even when the outer manifest is recalculated.
The observed baseline uses DIO, 16 MB, 80 MHz. This is a strict format
and compatibility gate for initial flash only. The blank metadata must
never be used to reset a running installation as part of app-only OTA.
No actual OTA selection, rollback state or flash contents are inspected.
