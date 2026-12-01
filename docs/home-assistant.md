# Home Assistant integration (optional, offline model)

The initial contract uses MQTT sensor discovery as documented at
https://www.home-assistant.io/integrations/sensor.mqtt/ and
https://www.home-assistant.io/integrations/mqtt/. Reviewed 2026-12-01.
Three voltage sensors use V, voltage device class and measurement
state class. Discovery metadata is intended to be retained; numeric
states are not retained. Unknown values emit the numeric sensor's
documented None payload, never an inferred zero. The initial
expire_after value is 10 seconds; publishing cadence, actual broker
behavior and Home Assistant restart handling must be qualified.

A locally provisioned opaque 16-character lowercase hex ID identifies
the device, independent of IP address or actual hardware identifiers.
The offline generator accepts only the exact fixed topic structure
and phase range. DeviceStatus is assumed to have been freshly projected
by its trusted owner; state emission rejects snapshots over 1 second
old, offline network, future timestamp or out-of-range phase values.
The HA expiry adds to the underlying source age and capture age;
it is not an end-to-end source freshness guarantee. No MQTT transport,
broker configuration, actual credential handling, LWT/availability,
retained-state migration, subscriptions or commands are implemented.
No control entities are intended. Default-off activation and real HA
compatibility must be qualified before publishing any messages.

## Shared availability and initial message plan

The three discovery configurations reference one device availability
topic with the documented default online/offline payloads. Availability
messages are retained; measured states remain nonretained. The offline
message is also a candidate Last Will. The ordered startup plan
contains eight items: offline, all three discovery configurations, all
three measurement states, then online. Online requires a fresh
network-ready diagnostic snapshot, but does not assert that any phase
has a valid measurement. Per-phase None and expire_after remain separate.
The plan is not a delivery state machine. An actual transport must
configure the will before connecting, establish exclusive device identity,
confirm preceding publications before online, qualify acknowledgement,
reconnect, stop, retained cleanup and Home Assistant restart behavior.
No live broker, credentials, subscription or publication in this increment.

## Offline ordered confirmation transaction

StartupTransaction makes the eight-message plan single-use and
serial: one outstanding message, with a connection generation and
one-based ordinal. No next message is issued until confirmation
matches both fields. An invalid or failed confirmation, duplicate
claim, rollback, cancellation or timeout rejects the transaction.
The provisional limits are three seconds per confirmation and twenty
seconds overall. The three phase states come from one frozen
network-ready snapshot, which must remain at most one second old
through the final online confirmation. A current network-ready
snapshot is also required at each state/online issue. This is a
strict initial publication budget, not a network timing guarantee.

The owner must bind confirmation to actual QoS 1 PUBACK and unique
connection generation, revalidate network and configuration admission
while pending, and discard a rejected transaction. No packet IDs or
broker acknowledgements are fabricated by this model. Confirmation
does not prove Home Assistant received or rendered the value.
If online was sent before a failure, its effects cannot be recalled;
the actual transport must qualify retained offline/LWT cleanup,
including uncertain writes and disconnect. No automatic retry,
transport or live publication is implemented.

## Offline reconnect ownership

ConnectionOwner binds the startup transaction to a fixed configured
identity and increasing boot-local connection generation. Reservation
requires externally established opt-in, network readiness, verified
broker, exclusive identity and configured will. Those flags are
prerequisites supplied by the transport owner, not verified here.
Loss of admission, wrong or failed confirmation, timeout or disconnect
requires cleanup. Only confirmed retirement permits a fresh transaction;
uncertain cleanup locks the owner. Confirmation of retirement must
include handling of retained online state, not just socket closure.
No transport operation, actual retained cleanup or retry timer is
provided. The online state means initial publications were confirmed
by the caller, not that measurements are still fresh; ongoing state
publication and time checks require a later runtime owner. Generation
uniqueness is only within one lifetime; boot/restart and actual broker
session/packet-ID binding must be qualified independently.

## Periodic state batches

After confirmed startup, the offline connection owner schedules a
three-phase batch no earlier than five seconds after the previous
completion. Each batch freezes a single network-ready diagnostic
sample. All phase publications and confirmations must occur while
that sample is at most one second old. An early idle poll issues
nothing; invalid data when due, a second pending claim, failed or
wrong confirmation, rollback or expired active sample requires
cleanup. Ordinals continue after the eight startup items and never
wrap; each connection has its own generation. On a new connection,
startup and periodic state begin anew after confirmed retirement.
The cadence and freshness limits are provisional. No actual timer,
PUBACK mapping, broker transport, retry or retained cleanup is
implemented. A caller must poll and enforce the real transport
deadlines; this does not guarantee end-to-end freshness.

## Target link diagnostic

POWERWATCH_HA_QA defaults off and is enabled in the existing
nonpublished opt-in target CI build only. The shared offline
smoke exercises eight startup and three periodic publications
with synthetic time, identity and confirmation evidence, plus
retirement. No transport exists in the probe. It uses a static
caller-owned aggregate limited to 2048 bytes; this excludes
temporary stack and any future MQTT allocations. Host regression
executes the same function. CI checks the default ELF excludes
the diagnostic entry point and opt-in ELF includes the entry,
shared smoke, startup and periodic APIs. Actual ESP32 execution,
TLS/broker behavior, packet-ID mapping and memory peaks remain
unqualified.

## Offline MQTT confirmation mapping

ESP-MQTT release-v5.5 documents MQTT_EVENT_PUBLISHED for QoS 1/2
with a message ID, and retransmission of unacknowledged messages.
See https://docs.espressif.com/projects/esp-idf/en/release-v5.5/esp32/api-reference/protocols/mqtt.html.
MqttConfirmation binds the enqueue result to one pending internal
ticket in a single client lifetime. It accepts nonzero 16-bit IDs,
consecutive ordinals, and a matching connection generation.
A bounded 256-ID history rejects reuse, including reuse after an
acknowledgement. Exhaustion requires planned retirement; this
small conservative qualification limit is not an acceptable
production connection lifetime without separate evaluation.
The owner must serialize enqueue results and queued events, reject
event overflow, bind callbacks to the immutable client generation,
and confirm actual client/outbox retirement before reusing storage.
This mapper does not authenticate events, prevent SDK retransmission
or qualify delivery, timeouts, MQTT session cleanup or broker behavior.
No actual SDK client is invoked.

The shared offline target diagnostic now includes MqttConfirmation
and routes its eleven simulated acknowledgements through distinct
packet IDs before advancing the connection model. The aggregate
2048-byte static limit remains unchanged. Opt-in ELF checks require
both mapping methods. The diagnostic does not qualify SDK callbacks,
actual QoS delivery, outbox cleanup or a long-running session.

## Incremental-ID qualification policy (supersedes 256-entry table)

ESP-IDF v5.5.6 pins ESP-MQTT at
0e9ec171b448db2101ea537300976b7ffe595941.
Its Kconfig defaults MQTT_MSG_ID_INCREMENTAL off; lib/mqtt_msg.c
increments last_message_id and skips zero when enabled.
See the exact pinned sources:
https://github.com/espressif/esp-mqtt/blob/0e9ec171b448db2101ea537300976b7ffe595941/Kconfig
https://github.com/espressif/esp-mqtt/blob/0e9ec171b448db2101ea537300976b7ffe595941/lib/mqtt_msg.c

The offline mapper now accepts any valid initial packet ID, then
requires the exact next ID, with no wrap, gaps or reuse. It tracks
only the last ID, ordinal and pending ticket. The finite ID range
still requires planned transport retirement before wrap. Remaining
IDs must cover an entire new phase batch and an explicit offline
publication before retirement. This is an owner obligation, not
implemented cleanup. At the nominal three states per five seconds,
a fresh full ID range lasts approximately 30 hours, not indefinitely.
The default random-ID configuration is incompatible with this model.
The current SDK configuration is unchanged; a future dedicated MQTT
client must qualify incremental mode, absence of other ID allocators,
actual retransmission and event lifecycle before activation.

## Callback mailbox boundary

MqttEvents is a bounded single-producer/single-consumer ring for
eight copied event records. Only connected and published events
are queued. Disconnect, error, deleted, invalid generation/ID,
unknown event or overflow latches rejection. A fault hides queued
events; the owner must recheck rejection and current transport
admission immediately before consuming confirmation or issuing
another publication. A concurrent fault cannot revoke an event
already consumed. The producer must be serialized by the actual
SDK adapter, the consumer must run outside the callback, and the
mailbox must remain alive until producer shutdown and drain are
confirmed. No callback registration, SDK client, queue reset,
network I/O or actual cleanup is implemented here. No SDK pointers
or event data payloads are retained. The host test exercises ring
wrap, overflow, faults and 10000 ordered cross-thread handoffs.

### Target synchronization correction

Xtensa does not guarantee lock-free std::atomic<unsigned> in this
toolchain. The mailbox now uses the existing ESP-IDF task-context
portMUX critical-section pattern, with std::mutex on host. Each
operation protects the entire fixed-size event copy and queue state;
no transport, allocation or logging occurs under the guard.
The mailbox is not lock-free or suitable for ISR use. Its static
size cap is 256 bytes. Critical-section contention and timing on
actual hardware remain unmeasured.

The shared diagnostic now queues its synthetic connected event
and all eleven synthetic ACK events. Each ACK is deliberately
queued before binding the simulated enqueue result, and consumed
only after binding. It checks the queue rejection latch before
advancing the owner. This verifies the offline happy-path ordering,
not actual SDK scheduling or callback retirement. The static HA
workspace cap remains 2048 bytes; opt-in CI additionally requires
mailbox submit/take symbols.

## Planned ID retirement (offline model)

ConnectionOwner::next requires the caller's current remaining
incremental-ID count from the qualified mapper. Before each startup
publication it reserves all remaining startup messages and one offline
message. The first actual packet ID is not known until binding; a
near-wrap first allocation therefore may cause startup to abort,
before any online publication. A new periodic batch needs at least
four IDs (three phases plus offline). At an idle batch boundary with
one to three IDs remaining it issues retained offline immediately,
rather than another measurement. Zero remaining IDs, inadequate
mid-batch budget, invalid confirmation, admission loss or timeout
requires cleanup. A planned offline confirmation uses the same
generation and next ordinal, with a three-second cooperative deadline.
Successful offline confirmation marks the owner cleanup state, not
idle; verified client/outbox/callback retirement remains mandatory.
The shared synthetic smoke exercises IDs 65524 through 65535
including a complete startup, three measurements and offline.
This is not a real broker disconnect or LWT implementation.

## Offline event dispatch

MqttDispatch provides a single-owner boundary between the mailbox,
confirmation mapper and connection model. It requires identical
nonzero generations and current admission, waits for a connected
event, issues one message and binds the enqueue result. An early ACK
remains queued until binding. Duplicate connected, unexpected ACK,
wrong IDs, failed binding, timeout or a mailbox fault cancel the
model. The dispatcher consumes at most one event per pump and
rechecks the fault latch before advancing. The synthetic near-wrap
smoke now exercises this shared code through twelve publications.
The dispatcher is not a callback registration or transport driver.
Its references must remain exclusive until confirmed actual client
retirement; a concurrent fault can still occur after a check, and
already-issued external effects cannot be recalled.

## SDK event translation (not registered)

ESP-MQTT pinned source 0e9ec171b448db2101ea537300976b7ffe595941
dispatches MQTT_EVENTS with event client and protocol version filled.
The typed callback adapter accepts one BEFORE_CONNECT followed by
a clean MQTT 3.1.1 CONNECTED (session_present zero), then PUBLISHED
events. It checks the expected client, event base/type and protocol,
and copies only the mailbox generation and packet ID. Unexpected
events, disconnect, invalid identity or invalid packet ID latch
failure. PUBLISHED is not by itself proof of QoS 1; the exclusive
future publisher must enforce QoS 1 and no other publishers or
subscriptions. No SDK payload pointers are retained. Host uses
minimal synthetic SDK structures, target compiles against the real
header and links a synthetic event probe only. Actual registration,
client lifetime, event loop teardown, TLS, outbox and publication
remain open. No SDK handle in the synthetic probe is dereferenced.

## Planned SDK retirement receipts

The pinned mqtt_client.c implementation sends a graceful disconnect
when stopping a connected client, then waits for STOPPED_BIT using
portMAX_DELAY. The MQTT task closes the transport and clears the
outbox before setting that bit. Destroy calls stop if running, then
destroys configuration/event loop and outbox; it does not check
the internal stop result. An outbox-size query on a null handle
returns zero, which is not evidence of actual cleanup.

MqttRetirement models the planned path only after confirmed offline:
successful stop outside the callback, empty outbox observed with the
still-valid stopped handle, successful event unregistration,
independently confirmed callback quiescence, then successful destroy.
The same generation and exact receipt order are required. A missing
or failed receipt locks the connection owner; a complete sequence
permits reuse. The caller must retain actual storage and references
even when locked until resource retirement is independently proven.
No SDK function is called by this model and no receipt is a guarantee
that the actual operation occurred. The existing low-level owner
retired(bool) remains available for separately qualified recovery.
Stop/destroy are not cooperatively bounded by the application ACK
deadline; a real driver must address blocked SDK calls, uncertain
delivery, LWT suppression, abnormal cleanup and storage lifetime.
Do not treat a graceful disconnect as proof of retained offline.

## Unstarted SDK client diagnostic

The default-off HA QA path now constructs a fixed synthetic configuration
for powerwatch.invalid, TLS with the ESP certificate bundle, hostname
verification, explicit clean MQTT 3.1.1 session, retained QoS 1 offline
will and disabled automatic reconnect. Proposed buffer sizes are 1024
bytes each and outbox limit 2048 bytes, not measured allocation bounds.
The opt-in CI configuration enables incremental IDs, deleted-message
reporting and skip-publish-when-disconnected. The default firmware
configuration remains unchanged.

The new diagnostic invokes init/register/get-outbox-size/unregister/
destroy only when executed. It never starts the client and its private
event loop is created without a task in the pinned SDK. The synthetic
callback context is alive until destroy returns; this does not establish
retirement safety for a running client. Host mock tests verify exact
fields and five error paths. Target CI checks real SDK symbols, not
runtime behavior. No host, port or credentials are provisioned for an
actual broker. Real TLS, task stop and abnormal cleanup remain open.

The diagnostic CI additionally checks the exact ESP-MQTT gitlink,
rejects linked MQTT client functions in the default firmware and
checks that application source has no direct calls to the listed
live start/publish/enqueue/reconnect/subscribe/disconnect APIs.
This is a regression guard for the current unstarted diagnostic,
not a general static analysis of network side effects. A future
live driver needs a deliberately reviewed replacement for this guard.

## Bounded repeated unstarted diagnostic

The HA QA boot path attempts up to 100 unstarted client cycles, one
fresh generation at a time, with a task delay between cycles. Terminal
results latch and never issue another SDK call. Failure of destroy
retains the client handle and callback storage in a persistent QA
workspace (512-byte static cap, excluding SDK allocation and stack).
Other failures stop after the attempted cleanup. The mock test checks
100 success cycles and six fault categories at cycles 1, 50 and 100,
including retained callback storage on destroy failure. No actual
network calls, measured runtime bounds, heap qualification or hardware
execution are established. The SDK remains never started.
