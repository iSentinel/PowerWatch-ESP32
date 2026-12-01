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
