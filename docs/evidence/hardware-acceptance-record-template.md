# GEEK cardless hardware acceptance record

Status: NOT RUN. Template, not an acceptance claim.
Copy the record privately for each physical board and each exact build.
Do not commit flash backups, unredacted serial captures, tokens, UUIDs,
Wi-Fi credentials, serial numbers or private network addresses.

## Reference Foundation QA artifact

- Source: 270a09da3530902832801d094654946b0251a9d3
- CI: 47704301570 (five jobs passed).
- Artifact: 16010054994 (independently verified).
- ZIP SHA256: ad8ffc64b1df5b110398e553b94c07c7593469741ae1aa9bdcd11ae6184c0e8e
- App SHA256: bf2bff08336b324b8539efbbe587876a5d9b83271703a39336db736a12454e3a
- App size: 1089056 bytes; slot: 6291456 bytes.
- Unsigned Foundation artifact; external integrations disabled by default.
- The local serial device VID/PID 1a86:55d3 is not a positive board identity.

## Independently verified retained profile candidates

Source af5492c45723a4212d9b4f1b2d8c9f48a761af7a, run 48355186743,
all six jobs PASS. Foundation and Cardless Local are separate candidates.
See cardless-artifact-qa-20261209.md for artifact IDs, CI job IDs and
independent manifest digests. Retain the chosen exact bundle privately
before artifact expiry; reverify with the independent digest before any
separately approved hardware attempt. Neither candidate is approved for
flashing by this record. The earlier Foundation reference above is
historical, not a requirement to use an older image.

## Record identity and preconditions

| Field | Actual evidence |
| --- | --- |
| Board model/revision confirmed physically | NOT RUN |
| Intended USB interface confirmed by owner | NOT RUN |
| Existing firmware/recovery method | NOT RUN |
| Private original flash backup verified | NOT RUN |
| Exact tested commit/artifact/hash | NOT RUN |
| Intended profile (foundation or cardless-local) | NOT RUN |
| Trusted CI job and independent SHA256SUMS digest | NOT RUN |
| Offline verifier with --expected-manifest-sha256 | NOT RUN |
| Owner device/flash approval | NOT RUN |
| Boot capture identifier (sanitized) | NOT RUN |

No flash or reset is authorized by this template. Stop on any identity,
backup, flash layout or device mismatch. Never erase or change eFuses.

## Foundation (no card, no external integrations)

| ID | Observation | Result |
| --- | --- | --- |
| F01 | Normal boot, no restart loop or watchdog | NOT RUN |
| F02 | Flash size, PSRAM/heap and reset diagnostics | NOT RUN |
| F03 | Unknown voltage until admitted measurement | NOT RUN |
| F04 | LCD color bars and full border | NOT RUN |
| F05 | Backlight short press; long press screen switch | NOT RUN |
| F06 | Twenty screen changes; no DMA timeout/clipping | NOT RUN |
| F07 | Ten-minute idle, record resource minima | NOT RUN |
| F08 | No MicroSD; history and external integrations disabled | NOT RUN |
| F09 | Resource log reviewed, unavailable samples explained | NOT RUN |

Run the offline reviewer on a sanitized single-boot capture.
Example diagnostic evidence profile (not a memory or stability threshold):

    python3 tools/review_resource_log.py capture.log --minimum-resource-samples 11 --minimum-resource-span-ms 600000 --maximum-resource-gap-ms 65000

Add --forbid-worker shelly --forbid-worker telegram --forbid-worker https
to reject unexpected worker records. Silence alone does not prove that
a worker never ran. No worker observations are required for this profile. The complete
LCD-M01–M10 procedure in hardware-acceptance.md still applies.

## Separately admitted local hybrid workload

| ID | Observation | Result |
| --- | --- | --- |
| H01 | Qualified private meter, independent reference and network | NOT RUN |
| H02 | Confirmed fresh measured three-phase baseline | NOT RUN |
| H03 | Loss of meter with reference available; inferred outage | NOT RUN |
| H04 | Both unavailable; unknown, no fabricated voltage | NOT RUN |
| H05 | Measured recovery after RPC confirmation | NOT RUN |
| H06 | Wi-Fi reconnect, no duplicate task | NOT RUN |
| H07 | LCD response during polling, resource and Shelly stack evidence | NOT RUN |

For a separately planned ten-minute observation of both streams, use the
Foundation flags plus --require-worker shelly --minimum-worker-samples 11
--minimum-worker-span-ms 600000 --maximum-worker-gap-ms 65000
--minimum-shared-span-ms 597000, with --forbid-worker telegram
--forbid-worker https (not --forbid-worker shelly). Do not
manipulate live mains wiring. Use an admitted isolated fixture.

## Separately admitted external workloads

| ID | Observation | Result |
| --- | --- | --- |
| T01 | Independent time and TLS qualification | NOT RUN |
| T02 | Dedicated Telegram test target; exact delivery identity | NOT RUN |
| T03 | Confirmed offline/online edit; no duplicate send | NOT RUN |
| T04 | Cancellation and ambiguous response; pending retained | NOT RUN |
| T05 | Dedicated Healthchecks target and exact application reply | NOT RUN |
| T06 | Thirty-minute workload, heap and required worker observations | NOT RUN |
| T07 | Physical NVS delivery state and interruption recovery | NOT RUN |

For an admitted 30-minute observation use 31 distinct samples and
1800000 ms minimum span per applicable stream, 65000 ms maximum gap,
and 1797000 ms minimum shared span. Explicitly select only the workers
required for that workload. Capture long enough to accommodate staggered
sampling; the count and span refer to valid observations, not wall-clock
test duration. These illustrative bounds are not physical acceptance criteria.

These tests require separate configuration and admission; the
Foundation artifact does not activate the above integrations.
SvitloBot positive response qualification, authenticated time transport
and OTA transition guard are still open. Do not use a production target.

## Result rules

Use PASS, FAIL, BLOCKED or NOT RUN and reference sanitized evidence
for every executed item. Keep one boot per log and record actual
workload duration. Report minima and unavailable/malformed samples
without inventing a resource threshold. The reviewer is diagnostic,
not an acceptance authority. A missing required worker, zero watermark,
malformed record or clock regression needs investigation.
Foundation PASS alone does not qualify networking, physical NVS,
external workloads or the complete product. Optional MicroSD history
is not a core release requirement.
