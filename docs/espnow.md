# Optional ESP-NOW diagnostic telemetry

Status: offline proposed format only. No radio activation or SDK calls.
The intended feature is a read-only auxiliary display of measured voltage,
not a control plane or a substitute for the Shelly measurement owner.
The receiver must never update outage events, Telegram, Healthchecks,
forecasts, switching logic or credentials from this data.

## Candidate wire format version 1

Fixed length 40 bytes; no packed C++ object is transmitted.

| Offset | Size | Field |
|---|---:|---|
| 0 | 4 | ASCII PWEN |
| 4 | 1 | Version 1 |
| 5 | 1 | Kind 1, voltage |
| 6 | 2 | Reserved zero |
| 8 | 8 | Nonzero opaque source, little-endian |
| 16 | 8 | Nonzero boot identity, little-endian |
| 24 | 8 | Nonzero sequence, little-endian |
| 32 | 6 | L1/L2/L3, three little-endian uint16 tenths of volts |
| 38 | 2 | Reserved zero |

The only voltage values are 0–4000 and 65535 (unknown). Zero is a
measured value, not an inferred outage. The source projection rejects
a future/stale diagnostic snapshot (age greater than 1000 ms) or
network not ready, preserving the existing conservative DeviceStatus
boundary. A valid fresh snapshot may contain three unknown readings.
The payload carries no raw addresses, names, credentials or timestamps.
Its boot identity and sequence are caller-provided; validity of these
fields is not evidence of authenticity or replay protection. The
decoder only checks structural validity, not integrity or peer identity.
A CRC would not authenticate the source.

## Prerequisites before any radio integration

Use explicit opt-in and a separately qualified encrypted unicast peer,
no open broadcast or automatic pairing. Qualify key provisioning,
peer identity binding, boot/session admission, replay and age policy,
delivery uncertainty, channel sharing with Wi-Fi STA and actual memory
and timing on the identified board. A receiver may only display
qualified fresh telemetry; it must hide unknown/stale data. No
assumption of synchronized uptime or remote measurement freshness
from a sequence alone. No wire format or SDK compatibility is
declared final. Source and receiver models remain independent of
the measured outage engine. Hardware and live interoperability
tests remain NOT RUN.

## Offline single-source receiver

VoltageReceiver is a single-owner projection for one explicitly
qualified source, boot, opaque peer and policy revision. All four
external gates (enabled, verified peer, encrypted unicast, qualified
session) are required on every accept/read. Loss of admission or local
monotonic rollback permanently revokes the instance. The model does not
establish any of those gates. Frames must match the expected source and
boot; sequence must be strictly greater than the last accepted value.
Malformed, duplicate, reordered or excessively delayed queued frames
cannot refresh the previous sample. The watermark survives local sample
expiry but not destruction or reboot. There is no automatic boot change.
The caller must independently qualify a new session and prevent replay
across receiver restarts.

Local receipt age may not exceed 1000 ms at acceptance; display expires
at 5000 ms after actual receipt (exclusive boundary). These provisional
limits do not establish the age of the remote measurement or bound
radio delivery delay. Only separately qualified telemetry may reach a
real auxiliary display. The output is a separate read-only record,
never a local measurement or a source for power events. No radio,
credential handling, pairing, persistent replay state or synchronization
is implemented. Host fixtures cover receipt boundaries, source and
boot mismatch, sequence gaps, max sequence, gate loss and rollback.

## Target link diagnostic

POWERWATCH_ESPNOW_QA defaults off. The combined opt-in CI build links
the same synthetic smoke executed by Host QA: fresh three-phase
projection, duplicate rejection, expiry, next sequence and revocation.
The default firmware and separate HA-only configuration must exclude
the diagnostic entry point. No radio APIs are called by this smoke.
Target compilation does not establish runtime, peer authentication,
ESP-NOW coexistence, delivery or remote measurement age.

## Proposed restart admission contract

The existing wire boot field is structurally opaque. The new optional
session owner imposes a stricter candidate interpretation: an externally
qualified, monotonically increasing sender epoch. A verified durable
checkpoint binds source, peer, policy revision and highest admitted epoch.
A zero watermark is valid only in an explicitly enrolled record, not
when storage is missing or corrupt. An authenticated fresh epoch greater
than the watermark is proposed for storage, and the receiver binding is
released only after an exact, independently verified durable readback.
Failure or uncertain commit locks the owner. One instance admits one
session; after receiver restart, the previous sender epoch is rejected.
The sender would therefore need to rotate its epoch on receiver restart
as well as its own restart. This conservative policy may reduce availability.

This is an offline contract, not an implemented persistent replay defense.
The caller must enforce exclusive ownership, revalidate admission,
revoke the associated receiver, and establish a new authenticated session.
The store must prevent rollback and ensure durable readback; the sender
must establish genuine fresh epochs. No storage adapter, key exchange,
epoch allocator, restart signaling or radio operation is implemented.
Direct VoltageReceiver construction remains available for synthetic tests,
not a qualified runtime bypass. The shared smoke uses synthetic receipts.

### Candidate checkpoint bytes

The offline PWEC v1 record is 44 bytes: ASCII PWEC, version 1,
three reserved zero bytes, four LE64 integers (source, peer, revision,
epoch), and LE32 CRC-32/ISO-HDLC over the first 40 bytes. Source,
peer and revision must be nonzero. Zero epoch is structurally legal,
but only an independently verified enrolled record may admit genesis.
All single-bit corruptions are rejected by the host fixture; Python
struct and zlib independently check the exact wire representation.
CRC is not authentication, anti-rollback protection, or proof of
durability. There is no NVS access or automatic recovery from missing,
invalid or rolled-back data. The exclusive owner must independently
establish those properties before admitting a session.
