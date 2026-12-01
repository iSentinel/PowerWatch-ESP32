# MQTT runtime acceptance — pending execution

Baseline bc26dd0, CI run 46647635301: all four jobs PASS. These
are host/mock and target compilation results, not ESP32 execution.

## Admission and isolated build

Use a positively identified GEEK V1.1 or independently qualified
ESP32-S3 emulator. Neither was available at the 2026-12-01 checkpoint.
Follow hardware-acceptance.md for private flash backup and recovery.
Do not access an unidentified serial device, erase all flash, change
eFuses or use a production board. No real credentials in QA fixtures.

Build a clean reviewed commit with ESP-IDF v5.5.6 and MQTT gitlink
0e9ec171b448db2101ea537300976b7ffe595941 in a private scratch directory.
The HA-only configuration adds these overrides to sdkconfig.defaults:

    CONFIG_POWERWATCH_HA_QA=y
    CONFIG_MQTT_MSG_ID_INCREMENTAL=y
    CONFIG_MQTT_REPORT_DELETED_MESSAGES=y
    CONFIG_MQTT_SKIP_PUBLISH_IF_DISCONNECTED=y

Keep LOCAL_HYBRID, LOCAL_MANAGEMENT_QA and SCHEDULE_PREVIEW off.
Record effective config, source commit, SDK gitlink, compiler,
binary hash and flash layout. Do not publish a QA image as a release.
The diagnostic uses powerwatch.invalid; it never starts the client.
The ha-only-compile CI job builds this configuration separately,
checks disabled unrelated options and the expected SDK symbols,
verifies the temporary flash package, records hashes and removes
its scratch directory. It does not publish the opt-in binary or
run it on a device.

## Phase A: unstarted SDK (no broker)

| ID | Scenario | Required evidence |
|---|---|---|
| MQ-A01 | Isolated boot, no private profiles | HA QA PASS, normal monitor loop, no watchdog |
| MQ-A02 | Synthetic startup/periodic/retirement | PASS, no actual MQTT traffic |
| MQ-A03 | Real init/register/outbox/unregister/destroy | PASS, per-call timing and return status |
| MQ-A04 | Network isolation | No broker attempt or DNS for powerwatch.invalid |
| MQ-A05 | Repeated allocation and destruction | Proposed 100 cycles, fresh context each cycle |
| MQ-A06 | Resource accounting | Before/after internal free/largest/minimum, PSRAM, main stack |
| MQ-A07 | Lifecycle failure injection | No new client on uncertain retirement |

The repeated diagnostic now attempts up to 100 unstarted SDK cycles,
with fresh boot-local generation and a task delay between successful
cycles. It reports completion every ten cycles and stops on the first
fault. The persistent context is retained after uncertain destroy.
Host mock tests exercise faults at cycles 1, 50 and 100. Per-call
instrumentation, physical execution and resource evidence remain open.
Do not report A05–A07 PASS from mock or compilation results.
Do not retry after uncertain cleanup. Set resource thresholds from
measured results, not assumed free-heap or stack headroom.

## Phase B: running client (future)

Requires a separately reviewed default-off transport and isolated
broker with fresh test credentials and identity. Phase A alone does
not qualify this stage or authorize a real broker connection.

| ID | Scenario | Required evidence |
|---|---|---|
| MQ-B01 | Correct TLS/name and clean 3.1.1 session | Actual authenticated event trace |
| MQ-B02 | Invalid CA/name/time or resumed session | No admitted publications |
| MQ-B03 | Startup and periodic QoS 1 | Broker-side exact topic/payload/retain and PUBACK mapping |
| MQ-B04 | Delayed/duplicate/missing ACK or overflow | Reject; record uncertain external effects |
| MQ-B05 | Network loss before/after online | Broker-observed LWT/offline; no retained voltage |
| MQ-B06 | Planned ID retirement | Offline ACK, stop, outbox, unregister, drain, destroy |
| MQ-B07 | Blocked stop or failed teardown | Quarantine client/context; no forced reuse |
| MQ-B08 | Reconnect and broker restart | Fresh generation and no duplicate owner |
| MQ-B09 | Extended beyond a full ID range | Session renewal and measured resource trend |
| MQ-B10 | Actual HA discovery and expiry | Zero distinct from unknown, availability and expiry |
| MQ-B11 | Coexistence with monitor | LCD timing, Wi-Fi, heap, stack and deadlines |

SDK stop waits portMAX_DELAY. Application timeout does not establish
API completion. Do not free a running client or abandon live callback
storage; graceful disconnect does not prove broker LWT or offline.

## Evidence

Record test ID, source/config/binary hash, hardware identity privately,
start/end times, expected/observed outcome, sanitized logs and measured
resources. Each test is PASS, FAIL, BLOCKED or NOT RUN. Never publish
credentials, private keys, identifiers or flash backups. Preserve
evidence and recovery backups; remove only temporary QA build copies.
Keep compile, host, device, broker and HA UI results distinct.
