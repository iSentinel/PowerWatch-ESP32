# Telegram message intent (development policy)

Only a host-tested pure policy is implemented. A fresh, confirmed all-phase
present state may edit an acknowledged existing message. A confirmed
absent-to-present edge selects create; an initial baseline may create if
no prior identity is known, or edit if it is known. Partial or absent
supply does not publish voltage. Unknown, stale and unconfirmed readings
must not create or edit a voltage message. Partial-to-present does not
rotate an existing message in this initial policy.

Sequence is boot-local. Gaps, regression, contradictory event metadata,
lost continuity or ambiguous delivery require reconciliation. Never retry
an uncertain create blindly: a remote success with a lost response could
produce duplicates. A caller must handle boot identity, durable message
identity, event acknowledgement (including non-publishing states),
freshness, rate limits, retry and reconciliation before activation.
An unknown identity is not proof that no message exists; initial create
requires an explicitly initialized new channel state. This is not yet a
durable protocol, Telegram client or working integration. No API traffic,
tokens or production changes.

## Delivery transaction model
The pure planner requires explicit initialized chat and boot scope. It returns
a proposed next state, not permission to send before successful atomic
persistence. A pending operation survives an ambiguous result and requires
reconciliation; a stale attempt or mismatched chat/message cannot acknowledge
it. Proven rejection clears pending without consuming the supply sequence.
A confirmed nonpublishing state can advance the acknowledged event without
network access. A confirmed absent-to-present edge can then rotate the message.
A reboot, skipped event or unknown delivery requires explicit reconciliation.
The host fixture simulates persistence only; no NVS codec, writer, actual
network call, automatic recovery or live channel is implemented.

## Rate-limit gate
Bot API reference: https://core.telegram.org/bots/api#responseparameters
A verified HTTP 429 with valid Bot API rejection may use parameters.retry_after
(seconds). Development defaults: at least 60 s between completed attempts,
respect any longer server delay, and latch after three consecutive rate-limit
rejections. Missing retry_after uses the minimum only when rejection itself
is proven; malformed/unverified or ambiguous replies must not be classified
as proven rejection. Permanent or uncertain outcomes latch the gate. Clock
regression or unrepresentable deadlines fail closed. These defaults are
provisional. The gate is boot-local, not a persistent cooldown or an API
decoder. Reboot must not bypass a real server delay; persisted recovery and
single-writer integration remain open.

## Delivery record v1
A byte-defined 64-byte little-endian record holds explicit initialized state:
magic PWD1, version at offset 4, pending action at 5 (0 none, 1 create,
2 edit), reserved zero bytes 6–7, signed chat ID at 8, nonnegative message ID
at 16, boot ID at 24, acknowledged sequence at 32, attempt ID at 40,
pending sequence at 48, reserved zero bytes 56–59, IEEE CRC32 at 60.
All integer fields at offsets 8–48 are eight bytes. Missing or corrupt
records must not silently initialize a new channel. CRC is not authentication.
No credentials, storage operations or persistent cooldown in this version.
Pending recovery requires reconciliation, not replay. A storage owner must
atomically commit and verify the exact record before any send.

## Bot API response decoder
Use pinned SDK cJSON with a 16 KiB body limit and depth 16. Require caller
confirmation of authenticated, complete response and cleanup. HTTP 200 must
contain boolean ok=true and matching Message chat/message ID for the
owned pending operation. HTTP 429 requires ok=false, matching error_code,
description, and a positive integer retry_after; absent/malformed retry
metadata is conservatively uncertain. Selected 4xx rejections are terminal.
Unexpected, incomplete or contradictory responses are uncertain. No inline
message mode, live transport, credentials or network calls. Decoder does
not prove TLS or resource qualification; these are caller obligations.

## Storage-independent delivery owner
The owner requires an existing valid nonpending record. A prepare action
returns persist_then_send only after successful store write and exact
readback. A second prepare while an attempt is active cannot authorize a
second send. Loading a pending record, storage failure, corrupt readback,
or mismatched/uncertain completion fails closed. Only a verified accepted
reply can settle pending in this increment. In particular, 429 leaves
pending and locks until persistent cooldown and rejection settlement are
implemented. The mocked store assumes atomic committed writes; no actual
NVS behavior is claimed. One caller, one exclusive store, one call to send
per returned authorization are mandatory runtime contracts. No real API
traffic, automatic channel initialization or reboot reconciliation.

## NVS adapter
The adapter uses an existing pw_telegram/delivery_v1 blob, read-only load,
then read/compare, set and commit under an exclusive owner. No automatic
initialization, erasure or migration. The owner verifies exact readback
before sending. Mock SDK tests exercise commit failures and restart with
pending records. The comparison is not a cross-task/process CAS; exclusive
ownership is mandatory. The disabled boot smoke opens no NVS handle and
does not issue a request. Actual flash power-loss behavior, channel setup,
persistent cooldown and runtime reconciliation remain unqualified.

## Persistent cooldown v2 (supersedes v1 and accepted-only owner)
The same 64-byte envelope now uses version 2, byte 6 for consecutive
429 count, bytes 56–59 for cooldown seconds. Version 1 fails closed;
no automatic migration of legacy records. The existing NVS key is kept
so an old blob cannot be silently replaced. No live records deployed.
A verified 429 atomically clears pending without acknowledging its event
and persists the full delay and failure count. Successful delivery
persists a 60 s delay. Reopening a record restarts the full stored wait
using monotonic time, regardless of wall-clock validity. Nonpublishing
acknowledgements may proceed during cooldown. New boot identity still
requires explicit reconciliation; no automatic cross-boot send.
A third consecutive 429 persists a latch. Unrepresentable delays,
uncertain replies, clock regression or storage failure fail closed.
Mock QA is not physical power-loss qualification.

## Text request preparation
The pure request encoder selects sendMessage or editMessageText from a
valid pending delivery record. It uses numeric IDs within a conservative
52-bit bound, strict UTF-8, JSON escaping and a fixed 2048-byte buffer
with a 1024-byte input text limit. No parse_mode, inline mode, arbitrary
method or endpoint. No network access, credentials or permission to
send is supplied by this encoder. The actual sender must still prove
exclusive ownership, committed pending state, time/network admission,
TLS peer identity and one attempt per authorization.

## Initial Ukrainian voltage text
The projection requires fresh target-bound RPC evidence, a confirmed
matching classification and consistent latest-event metadata. It emits
a compact plain-text three-phase voltage message only for all-phase
present. Confirmed partial/absent events may be acknowledged by the
existing planner without publishing text. Inferred outages, unknown,
stale, invalid and mismatched measurements do not generate voltage text.
Values are rounded to one decimal place using the provisional 0–400 V
range and 30 V presence threshold. The layout is provisional; V5 media
and schedules are separate. No actual sender or durable event queue.

## Synchronous delivery chain
The template joins the measured projection, exclusive storage owner,
request encoder and response decoder. The mock driver checks that
pending state was committed before every POST. Verified acceptance
settles the record; 429 settles cooldown atomically. Unknown response or
write failure locks the chain. Identical accepted text is suppressed
within the same event sequence and boot-local owner. This cache is
volatile; it is not a persistent content hash. The chain assumes one
synchronous caller and a non-reentrant driver which rechecks live
admission before transmitting. No network driver, actual token, new
boot reconciliation or durable event history is supplied here.

## Manual HTTPS POST adapter
The adapter accepts only the two generated text methods and a bounded
token alphabet, constructs the fixed HTTPS Telegram endpoint, validates
TLS via the SDK CA bundle and common-name checks, and issues one manual
open/write/header/read/cleanup sequence. No application-level retry or
redirect. Initial response profile requires exact positive Content-Length
within a caller-owned buffer of at most 16 KiB. Chunked/oversize/truncated
responses, cancellation, late calls and cleanup failures are uncertain;
failed response buffers and local URL are cleared. The 10 s cooperative
budget is checked between blocking SDK calls, not a proven hard deadline.
The caller must validate admission and clear successful response buffers,
and must use the decoder before settling. SDK internal copies/log redaction,
real TLS/response framing and memory qualification remain open. The
disabled boot smoke sends nothing; no actual token or endpoint traffic.

## Explicit chunked response framing
The POST adapter now accepts explicit Transfer-Encoding: chunked only
when no Content-Length is present and the SDK agrees. SDK fetch_headers
also marks unknown-length responses as chunked, so the actual header
is required. Drain decoded bytes through zero-length read with complete
parser state; probe one byte at the exact capacity to reject overflow
including cached body data. Duplicate framing headers and mixed framing
are rejected. Host mock tests cover complete, incomplete, exact cap,
overflow and absent/contradictory headers. Physical parser behavior,
trailers, real deadlines and TLS remain to be qualified.

## Explicit target step bridge
TelegramRuntime joins the NVS store, delivery chain and one-shot POST
driver for an explicitly admitted synchronous step. Each driver borrows
the caller token and live gate, checks admission before and after heap
allocation and after the request, then wipes its response buffer when
destroyed. Loss of the gate after sending is uncertain, not safe retry.
The caller must enforce exclusive NVS/transport ownership, immutable
bot identity, fresh network and independently trusted time, and keep
the cancellation flag live throughout blocking calls. No task, actual
token loading, automatic boot reconciliation or real admission source
is supplied. Never call this blocking step on the LCD loop. The target
boot smoke invokes only an unconfigured disabled owner. Real target
memory, SDK copies and secret-log behavior remain unqualified.

## Bot scope and record v3
The delivery envelope extends to 72 bytes, version 3, bot ID at bytes
60–67 and CRC at 68–71. Existing NVS key remains unchanged; v1/v2 are
rejected, never migrated automatically. No deployed live records.
The configured bot ID must match the token's validated numeric prefix
and the durable record. Boot, chat or bot mismatch prevents loading the
delivery chain, before any write or request. Runtime owns an immutable
token copy, clears it on destruction, and accepts no per-step token
replacement. Prefix validation is not authenticated getMe verification.
Actual bot identity/permissions, private provisioning, boot recovery,
NVS power-loss and SDK log qualification remain open.

## Private Telegram profile
PWTG v1 is 160 bytes: token length at 5, zero reserved at 6–7,
meter IPv4 at 8, signed chat ID at 12, bot ID at 20, token padded
to 128 bytes at 28 and CRC32 at 156. Read-only pw_telegram/profile
requires explicit admission and matching meter IP. RAM buffers cleared
on failure/destruction. CRC is not encryption or authentication.
For a fresh device only, add --telegram to --hybrid --shelly in
tools/provision_wifi.py. Chat and token are hidden prompts; image is
private and unencrypted. The profile does not initialize delivery_v1
or start any worker. Existing device NVS must not be overwritten.
Token prefix remains only a configured identity hint.

## Reviewed boot-rebind proposal
A pure planner can propose a new boot scope only for the exact reviewed
valid record and explicit approval. Bot and chat must match. Pending,
third-429 latch and exhausted attempt counter require manual reconciliation.
The proposal preserves message identity, attempt, cooldown and rate
budget, resets only the boot-local acknowledged sequence. A subsequent
confirmed present baseline edits an existing message; reboot is not
evidence of a grid outage or recovery. The existing owner starts the
stored delay again when loading. This is not an applied NVS transaction:
the exclusive reviewed commit/readback path, fresh initialization and
actual identity qualification remain open. Meter IP is profile-bound,
not in the delivery record; changing the profile needs separate review.

## Reviewed rebind commit
An explicitly admitted maintenance instance of DeliveryNvs can apply the
reviewed proposal once, before constructing a normal owner. It reads the
exact current record, checks the approved scope, writes via the existing
compare/commit path and verifies exact readback. The instance retires on
success or failure. Pending/latched states are not cleared. Any write or
readback failure is uncertain and must not be retried automatically.
This is not a multi-writer CAS; exclusive ownership and actual owner
approval are external obligations. No automatic boot invocation.
Mock NVS tests exercise commit, stale review, failed set, failed commit,
bad readback and preserved cooldown after loading a separate owner.

## Explicit fresh-device initialization
The maintenance API requires a separately confirmed new device and
explicit approval for bot/chat/boot. It requires an existing namespace
and exact NVS_NOT_FOUND for the delivery key, checked again immediately
before writing under the exclusive-owner contract. Existing records,
including corrupted/legacy records, are never replaced by initialization.
A commit/readback failure is uncertain and retires the maintenance
instance. A missing record is not proof of fresh hardware; that
attestation must come from an independent owner-approved process.
No automatic invocation or live initialization. The profile namespace
is not itself proof of identity, permissions or fresh hardware.

## getMe identity response verifier
As documented for Bot API 10.5 (2026-11-22), getMe returns BotFullInfo;
id, is_bot and first_name remain compatible with previous User responses.
The verifier requires status 200, complete authenticated response to the
exact getMe request with the configured token, unique root/result fields,
ok=true, is_bot=true and an exact expected numeric ID. Current getMe
numeric fields are integers; the verifier rejects noncanonical number
lexemes including fractional/exponent representations to avoid cJSON
rounding ambiguity. Unknown future fractional fields fail closed.
The decoder is not a transport, admission source or proof of rights in
a channel. No live request is made. See https://core.telegram.org/bots/api#getme
and https://core.telegram.org/bots/api#botfullinfo.

## Read-only channel permission check
The fixed endpoint allowlist includes getMe and getChatMember.
The member builder uses a negative numeric chat ID and expected bot ID.
The response verifier requires administrator status, exact bot identity,
and explicit can_post_messages and can_edit_messages booleans.
This is a conservative channel-only product policy, not a claim that
Telegram requires edit-other-users permission for all bot edits.
The response itself does not carry the chat ID; the caller must bind it
to the exact authenticated request. No permissions are modified.
See https://core.telegram.org/bots/api#getchatmember and
https://core.telegram.org/bots/api#chatmemberadministrator.

## Ordered runtime preflight
The explicit runtime configuration now requires both getMe and
getChatMember checks with the same profile token, in that order, before
loading the delivery owner. Each request has its own one-shot driver
and its response is verified before the buffer is destroyed. A failed
check prevents configuration and consumes the instance's preflight
attempt. There is no automatic retry. The caller must supply qualified
network/time/transport admission and exclusive ownership. This is a
startup snapshot of channel rights, not continuous authorization or
proof that a particular historical message is editable. Preflight
429 is not yet persisted across boots. No automatic worker or live
request is enabled by the disabled boot smoke.

## Explicit Telegram worker
A separate priority-3 FreeRTOS task owns one runtime, with provisional
12 KiB stack and 250 ms cadence; the LCD loop never performs its POSTs.
The boot-lifetime reservation is atomic and never reused, including
task creation failure. An explicit start supplies meter, boot ID and a
boot-lifetime thread-safe qualification callback. The callback must
independently qualify local runtime, time trust and transport and return
quickly. The adapter checks local STA, subnet, clock plausibility and
meter binding as well. Wait before preflight when closed; pause new
delivery on gate loss, latch uncertain results. A stop request is
permanent for the boot and cancellation is cooperative. Runtime
destruction clears its token before the task self-deletes.
The caller must exclude maintenance and other transport owners.
No automatic startup, real qualification callback, or physical QA.

## Durable startup cooldown
Runtime preparation now validates and loads the durable record before
preflight. It waits for the full stored cooldown on every load. Pending,
latched or wrong-scope records cannot start preflight. A verified
read-only 429 updates the same durable cooldown and consecutive rate
budget without allocating a delivery attempt or changing message ID.
The current worker then terminates locked, even after a successful
cooldown write. A third rejection prevents future loads; successful
delivery resets the budget, not read-only checks. If persistence fails,
the current owner locks but durability of the new delay is uncertain.
No automatic retry or reboot recovery is authorized. The worker's
running phase includes the startup wait and preflight; it is not proof
of live publishing. Hardware verification remains pending.

## Exclusive delivery storage lease
DeliveryNvs now enforces one admitted adapter instance across the
firmware process, using an atomic reservation on first read or
maintenance. It holds the lease until destruction, even when locked.
A competing instance is denied before NVS access. An approved
maintenance instance must be destroyed before a fresh runtime loads.
No same-instance multi-thread access, arbitrary direct SDK writer
protection or cross-boot lock is provided. An uncertain write still
requires review before another owner is admitted.

## End-to-end runtime mock QA
The host integration test links the actual TelegramRuntime, delivery NVS
adapter, POST adapter and pinned SDK cJSON, substituting only SDK I/O.
Synthetic responses cover the stored startup delay, closed gate,
ordered read-only checks, persisted pending before a message POST,
settlement, deduplication, pending/wrong boot scope, authenticated
429, failed permission check, failed NVS commit and incomplete response.
It does not execute FreeRTOS scheduling or real TLS/NVS hardware.

## Shared outbound worker admission
The explicit Telegram task and generic HTTPS task share a nonblocking
boot-local lease. Telegram acquires it before invoking its synchronous
step (including preflight and pending-state persistence). Busy is idle,
not uncertain delivery. Generic dispatch contention is a transient
failure subject to existing scheduler backoff. Failed SDK cleanup
latches the arbiter until reboot; neither worker can start another
request. No fairness guarantee or arbitrary direct SDK caller
protection is provided. No automatic activation. Actual scheduling,
latency, stack and heap qualification remain hardware work.

## Delivery kind and offline media binding (v4)
Record v4 retains the 72-byte layout and assigns byte 7 to text (0)
or photo (1). Older versions are rejected; no migration or mode switch
is automatic. Existing initialization remains text-only. Boot rebind
preserves kind. Text runtime scope and request builder reject photo
records. The independent media request preparation selects sendPhoto
or editMessageMedia from a valid photo pending record, captures exact
encoded bytes and validates them against the caller-provided committed
record before streaming. It also checks method and length. This is
not proof that the provided record was actually committed or that the
report matches the current observation. A future exclusive media owner
must establish both before POST. No live media path is enabled.

## Photo response verification
A successful photo transaction requires a nonempty array of at most
16 PhotoSize objects, with unique fields, nonempty file_id/file_unique_id,
positive integer dimensions and optional nonnegative file_size. Text
mode rejects a photo result. This verifies the response shape, not
the image contents. Delivery replies now also reject noncanonical numeric
lexemes and contradictory success/error fields. The integer-only
profile is deliberately conservative: future legitimate fractional
metadata may cause reconciliation rather than acceptance.

## Adaptive periodic cadence advisory

The offline C++ policy in periodic_cadence.hpp compares three phase
snapshots with the last caller-supplied acknowledged observation.
It accepts decivolts and explicit quality/freshness flags. The desired
interval is 10 seconds for a quality or validity transition or a
change of at least 5 V, 15 seconds for a change of at least 2 V, and
at least 60 seconds when stable. The fastest phase wins.

This is only a scheduling advisory, disabled unless selected by the
caller. The separate periodic_due helper cannot reduce the existing
60-second minimum, configured minimum, durable retry deadline or
admission/uncertain-result protections. Monotonic clock regression
fails closed. No delivery owner, NVS state, Telegram transport,
runtime feature flag, worker or physical firmware is modified.
A future runtime binding must use exact acknowledged snapshots,
qualified measurement freshness, event ordering and the durable
delivery transaction. No 10-second live ESP32 delivery claim.

### Bound measurement projection (offline)

The periodic_measurement.hpp adapter reuses voltage_projection to
admit only fresh, target-bound, consistent present-supply observations.
It copies the rounded decivolts, explicit threshold quality, observation
time and event sequence into a value object. Thresholds are supplied
explicitly and must be strictly ordered; there is no settings migration.
Partial, absent, stale, unadmitted or invalid observations are excluded
from periodic advice and remain the responsibility of event delivery.

Host tests cover immutable copied values, exact threshold boundaries,
target mismatch, expired and future observations, invalid inputs and
the existing 60-second delivery floor. This is not an acknowledged
baseline store or a delivery worker. The previously denied ACK model
write is not repeated. No device configuration, NVS or transport change.

### Measurement context compatibility

Cadence measurements now retain the source meter and explicit
threshold tuple alongside the observation time and event sequence.
The advisory compatibility predicate rejects different meters,
thresholds, event sequences, invalid snapshots and backward observation
time. The projection rejects publication timestamps preceding the
underlying observation. A different scope requires independent policy
handling, not ordinary periodic coalescing.

This is not receipt validation, durable ACK storage, event delivery,
or a send admission gate. It does not establish boot identity across
restarts. The existing delivery floor and transport are unchanged.
