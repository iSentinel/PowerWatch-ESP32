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

## Candidate app-only manifest v1

The separate offline inspector tools/ota_manifest.py accepts exactly
schema, project, board, profile, kind, version, sequence, commit,
image_size, image_sha256 and partition_sha256. The fixed values are
schema 1, powerwatch, waveshare_s3_geek, release and app-only.
Canonical bytes are ASCII JSON, sorted keys, compact separators and
one final LF, no duplicates or unknown fields, at most 2048 bytes.
Version is a numeric three-part release (each 0..65535, not 0.0.0);
sequence is nonzero uint64. App size is 1..6291456 bytes. Digests
and full Git SHA are lowercase hex and nonzero. The inspector requires
the externally supplied compatible partition digest and strict
increases in both release version and sequence. It checks application
size and SHA256; it does not validate the application executable format.

This is a preliminary release-only policy; development versions,
including the current 0.1.0-dev, are intentionally not admitted.
Bootstrap from a development image needs separate owner approval and
a qualified initial installation process. No real release is produced.
The installed identity and partition hash inputs must be obtained from
a trusted source in any future updater; CLI arguments and JSON claims
do not establish trust. The manifest must be independently authenticated
with a pinned release trust anchor before authorizing any real update.
There is no signing key, signature verification, persisted version floor,
flash operation or release automation in this increment.

## Host signature qualification

The candidate signature profile uses Ed25519 over the literal ASCII
domain "PowerWatch OTA manifest v1", one NUL byte, then the exact
canonical manifest bytes. The public key is a 44-byte Ed25519 DER
SubjectPublicKeyInfo, pinned by SHA256 supplied independently of the
manifest and download. The detached signature is exactly 64 bytes.
tools/verify_ota_signature.py calls the existing OpenSSL verifier on
bounded local copies of these public data. It also checks manifest
compatibility and image bytes. Host tests generate only ephemeral
fixture keys in a private temporary directory, exercise real OpenSSL
sign/verify and remove the temporary keys on exit. No release key
or production image is created or signed.

This candidate profile is not yet qualified on ESP32-S3; algorithm
availability, resource budget, trust-anchor provisioning/rotation,
trusted device state, image authenticity at boot and rollback
protection require independent qualification. An attacker-chosen key
and matching caller-supplied pin do not establish trust. The Host CLI
is an inspection tool, not an updater or an installation approval.

### Pinned SDK capability qualification

ESP-IDF v5.5.6 selects mbedTLS gitlink
2b96dd8eebe880f304c69976b3c2fa0c5100cbb6. Source inspection found
PSA EdDSA API identifiers in crypto_values.h, but the native
crypto_config.h enables ECDSA and secp256r1, not EdDSA/Twisted
Edwards. ESP-IDF Kconfig defaults ECDSA and secp256r1 on.
Identifiers alone do not establish implementation support.

The native CI now probes import of the public RFC8032 test key
and reports the PSA status without declaring Ed25519 qualified.
It also exercises OpenSSL-generated ephemeral P-256/SHA256
signatures using the pinned native mbedTLS libraries, with valid,
wrong-key, message/signature mutation, truncated/extended signature
and malformed-key fixtures. This is an algorithm capability test
only; it does not implement an OTA signature verifier. The default
target CI checks effective ECDSA/P256 config. Neither native success
nor target compilation establishes device verification or resources.
The Ed25519 manifest v1 host tool is unchanged. A future alternative
must use an explicitly versioned signature profile and trust anchor,
never automatic algorithm fallback.

## Offline boot reconciliation and release floor

Pinned ESP-IDF v5.5.6 source (components/app_update/esp_ota_ops.c and
components/bootloader_support/src/bootloader_utility.c) shows that
with rollback enabled a selected NEW image becomes PENDING_VERIFY,
and a subsequent boot aborts an unconfirmed PENDING_VERIFY image.
The current development configuration has not been changed to
enable this feature. The SDK has separate mark-valid and mark-invalid
operations; the latter can reboot on success.

The candidate offline policy keeps a verified confirmed identity
(version, sequence, app hash and slot), plus a separately journaled
candidate in PREPARED or APPROVED stage. A healthy pending candidate
must first record durable APPROVED state; only then may a separately
qualified implementation propose marking it valid. The confirmed
release floor advances only after independently observed valid boot,
matching selected/running identity, durable approval and currently
qualified health. If the previous confirmed image is running and
the candidate is independently observed INVALID or ABORTED, propose
clearing the candidate without advancing the floor. Unclear selection,
missing/mismatching state or an unverified identity locks the model.
Unknown pending health waits, never marks valid; the actual health
deadline must be supplied and enforced by future implementation.

tools/ota_boot_policy.py is a synthetic decision model with no flash
or storage operations. Test fixtures exercise interruptions before
and after approval/mark-valid and explicit rollback; they do not
establish atomicity or recovery of a real journal, actual bootloader
behavior, trust anchor continuity, persisted anti-rollback, health
qualification or successful device rollback. Any future adapter must
bind failed-candidate evidence to its exact identity/slot and implement
durable, independently verified write/readback ordering. No eFuse
anti-rollback or secure boot changes are authorized.


### Capability result

Run 46739297963 (6332dfb), native job 142971701308: pinned native
mbedTLS 3.6.7 verified the P-256/SHA256 fixtures (7 cases PASS).
The Ed25519 PSA import returned -135 (invalid argument); this
does not qualify Ed25519 and is not a general proof that all
Ed25519 implementations are unavailable. All five CI jobs passed,
including effective target ECDSA and secp256r1 configuration.
P-256/SHA256 is the provisional candidate for further target
qualification. No automatic fallback or existing v1 profile change.
A separate reviewed profile, exact curve/key and signature encoding,
pinned trust anchor and target execution are still required.

The pinned bootloader Kconfig.app_rollback declares both app rollback
and app anti-rollback default n. They remain unchanged. Application
release sequence is distinct from the eFuse security version and the
SDK OTA selection sequence. Neither is substituted for the other.

### Proposed offline P-256 signature profile v2

The separate host inspector uses ECDSA with SHA-256 and exact uncompressed
secp256r1 DER SPKI (91 bytes), with an independently supplied SHA-256 key
pin. The signed bytes are ASCII "PowerWatch OTA manifest P256 v2", one NUL
byte, then the unchanged canonical manifest schema-1 bytes. The signature
is a minimal DER sequence of two positive scalars in the curve order.
Both valid S representatives are accepted; signature bytes are not a
release identity. No Ed25519 fallback or change to the existing v1 tool.
This profile is proposed only, not production signing authorization.
Target verification, secure trust-anchor provisioning, resource
qualification and real boot/rollback remain pending.

The candidate target component ota_reliability authenticates exact v2
bytes with the pinned 91-byte P-256 SPKI shape, external binary SHA-256
pin, canonical DER scalars and bounded 2048-byte input. Its native CI
fixture uses OpenSSL-generated signatures over the canonical host
manifest and rejects changed bytes, wrong pins, bad DER and legacy
domain signatures. This primitive deliberately does not parse the
manifest or claim installation admission; canonical parsing, image and
partition binding, trusted key provisioning, runtime resource limits,
persistent rollback floor and boot acceptance remain separate gates.
No runtime call, flash operation or boot configuration is enabled.

The offline rollback model additionally requires a separately verified
failed-candidate observation bound to the exact journaled identity
(version, sequence, app hash and slot) before proposing candidate
clearance. Missing, mismatched, unverified or nonterminal evidence
locks the model; the confirmed floor remains unchanged. A future SDK
adapter must acquire this evidence from a coherent current observation,
not infer it from an INVALID/ABORTED flag alone. Synthetic policy only.

### Proposed OTA journal binary encoding (host only)

Schema 1 uses 108 bytes: eight-byte PWOT/schema/stage/reserved header,
48-byte confirmed identity, 48-byte candidate identity (all zero in
STABLE), and little-endian CRC32 of the preceding 104 bytes. Each
identity uses three uint16 version fields, uint8 slot, uint8 reserved,
uint64 sequence and 32-byte image SHA-256. Integers are little-endian;
stage codes 1/2/3 denote STABLE/PREPARED/APPROVED. Unknown codes,
nonzero reserved fields, invalid identities and nonincreasing
candidates are rejected even when CRC is recomputed. The CRC is a
corruption detector, NOT authenticity, rollback protection or proof of
durability. NVS atomic write/readback and independently verified
identity/freshness gates remain pending. No persistent writes are
performed by the codec.

The candidate C++17 OTA journal codec explicitly serializes little-endian
fields and uses the same 108-byte format without native struct packing.
A native executable compares decoding and byte-exact re-encoding against
the Python oracle using deterministic generated records, every single-bit
mutation of the three journal stages and CRC-resealed structural changes.
Invalid decode resets the output. The codec does not read/write NVS,
establish trust, or authorize an update.
