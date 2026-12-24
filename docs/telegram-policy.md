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

## Turning on the live status (`CONFIG_POWERWATCH_TELEGRAM`)
The board posts the power state to one Telegram channel: a new message
when the state changes, and edits of that message when the voltages
change.

| State | Message | Edited later |
|-------|---------|--------------|
| power on | «Є світло», after an outage «Не було 2 год 10 хв», voltages | yes, with new voltages |
| some phases off | «Світло є не на всіх фазах», voltages | yes |
| no power | «Світла немає з 14:05» (Kyiv time) | no |

An edit makes no sound. So when a phase stays outside the voltage limits for
15 seconds, the bot posts a new message with the voltages (`VoltageAlert`).
The return to normal only edits that message. It counts after 30 seconds at
least 3 V inside the limits, less when the limits are close together. A phase
without a value does not count as normal. The next alert comes 10 minutes
later or more. A phase without power is reported as «Світло є не на всіх
фазах» instead.

Where the state comes from (`components/telegram_policy/include/channel_state.hpp`):
- a confirmed Shelly reading (three readings in a row agree);
- the ping check: Shelly is silent while the reference device answers.
  Shelly is fed from the checked mains, so this means "probably no
  power". It must last 2 minutes, because a Shelly reboot or update looks
  the same. The outage time is when Shelly went silent. This needs both
  `--direct-mains` and `--independent-reference` in the hybrid profile.
- With no evidence at all (Wi-Fi down, both devices silent) the last
  state stays and nothing is posted.

If several changes happen during a pause, only the latest state is posted.
After a reboot the first state edits the last message (for "no power" a
new message is posted).

Requirements:
- `CONFIG_POWERWATCH_LOCAL_HYBRID=y` and a hybrid profile in NVS, so the
  Shelly worker runs for the meter;
- a Telegram profile in NVS for the same meter
  (`tools/telegram_profile.py`, bot token and chat ID);
- the board on backup power (see `docs/architecture.md`).

What happens at boot (`main/telegram_start.cpp`):
1. wait until Wi-Fi has an address;
2. start SNTP and wait for a plausible clock (TLS checks certificate
   dates; SNTP itself is not authenticated, the TLS chain still is);
3. pick a random 64-bit boot ID and start the Telegram worker.

Before the first request the worker binds the delivery record to this
boot (`bind_delivery_to_boot`): a new device gets a fresh record, an
existing record moves to the new boot. Turning the option on counts as
the owner's approval for creating and moving the record.

### When a send fails (`delivery_recovery.hpp`)
Nothing here locks the bot or restarts the board:
- Telegram says "no" (no rights, wrong chat, deleted message): the
  attempt is dropped. A failed edit forgets the message, so the next post
  is a new message.
- "Message is not modified" counts as success.
- Telegram says "too many requests": wait as long as it asks.
- No clear answer for an edit (timeout, cut connection, the board
  stopped during the send): the attempt is dropped and the edit is
  repeated later. Repeating an edit is harmless.
- No clear answer for a new message: Telegram may have posted it, so a
  repeat could make a second copy. The bot never repeats it by itself.
  The open attempt stays in NVS, also across a reboot, nothing more is
  posted to the channel, and every admin gets one private message:
  «Не знаю, чи дійшло останнє повідомлення в канал…» with a short code,
  for example `17-1a2b3c4d`. The part before `-` is the attempt number
  and is compared exactly. The part after it is a CRC-32 of bot ID,
  channel ID and attempt. `/status` repeats the question
  while it is open. The admin looks at the channel and answers with the
  code:
  - `/sent 17-1a2b3c4d`: the message is there. Its ID is unknown, so it is not edited;
    the next change of state posts a new message. If the open message is
    from before a reboot, the current state is posted as a new message.
  - `/resend 17-1a2b3c4d`: the message is not there; it is sent again after
    1 minute. If that try is unclear too, it gets a new code.
  An answer without the code, with an old code (an earlier problem), or a
  second admin's answer after the first one changes nothing; the bot
  replies «Код не підходить…». Attempt numbers only grow and are kept
  across a reboot, so the code from before a reboot still works for the
  same open message and never for another one.
  Bot and channel need no code of their own: a command reaches only the
  bot that reads it, and its record holds one bot and one channel. The
  record starts again (attempt numbers from 0) only after new
  provisioning with the same bot and channel; then a code from before
  gives the same text. Such an old answer is still never used: the first
  `getUpdates` after every boot drops all messages sent before it.
  Limits we accept: a CRC-32 is a check, not a secret; codes from two
  different boards differ only with a chance of 1 in 4 billion to clash.
  Without an admin list nobody can answer, so set `--telegram-admins`
  when you provision the board.
- The pause grows with failures in a row: 1, 5, then 30 minutes. The
  startup check (getMe, getChatMember) uses the same pauses.

The bot locks itself only when the delivery record cannot be read or
written. Then it starts again by itself after 30 minutes; the board is
not restarted (`docs/reliability.md`).

While the token or the channel is not confirmed, `TG` on the screen stays amber
and Healthchecks gets a fault after 10 minutes. Every failed check is logged:
`startup check failed: getMe, HTTP 401`. `getMe` is about the token and
`getChatMember` about the channel ID or the rights of the bot. HTTP 0 means no
answer.

## Bot commands for admins
The bot answers a few commands in a private chat, only to Telegram users
from the admin list. Messages from anyone else, and from groups, are
read and skipped without an answer.

| Command | Answer |
|---------|--------|
| `/start`, `/help` | list of commands, and buttons for them under the input field |
| `/status` | voltage now, or «Світла немає» / «Немає свіжих даних від Shelly» |
| `/today` | voltage and time without power since midnight |
| `/week` | voltage and time without power in 7 days, and the range of every day |
| `/quality` | how often the voltage was outside the limits, today and in 7 days |
| `/events` | the last 10 times when the voltage was outside the limits |
| `/outages` | how long there was no power today, yesterday and in 7 days |
| `/schedule` | planned outages of today and tomorrow |
| `/device` | state of the board: running time, last start, Wi-Fi, free memory inside the chip |
| `/chart` | picture with the voltage of the last 24 hours |
| `/export` | the same points as a table, file `voltage.csv` |
| `/settings` | settings that can be changed here, and how to change them |
| `/limits 207-253` | normal voltage in whole volts, above 30 and up to 400 |
| `/quiet 23-7`, `/quiet off` | hours when a new channel message makes no sound |
| `/report 22:55`, `/report off` | time of the evening message in the channel |
| `/maintenance 60`, `/maintenance off` | no channel messages for so many minutes, up to 1440 |
| `/defaults` | all these settings from the firmware again |
| `/sent КОД` | answer after an unclear new message: it is in the channel |
| `/resend КОД` | answer after an unclear new message: send it again |

How it works (`components/telegram_policy/include/bot_commands.hpp`):
- after the startup check (getMe, getChatMember) passes, the worker asks
  `getUpdates` for one message every 3 seconds, between channel posts;
- the first request after a boot uses offset -1 and drops what it gets,
  so commands sent while the board was off are never run later;
- every update ID is moved past, even for a message that the strict
  decoder refuses, so one bad message cannot block polling;
- a failed poll or answer is skipped; it never stops channel posts.

The admin list is the `pw_telegram/admins` NVS blob, PWTA v1, 44 bytes:
`PWTA`, version 1, count (1–4), two zero bytes, four signed 64-bit user
IDs (unused ones are zero) and CRC32 of the first 40 bytes. Without this
blob commands are off. Add it on a fresh device with
`--telegram-admins` next to `--telegram` in `tools/provision_wifi.py`.
To find your user ID, send any message to @userinfobot in Telegram.

The bot must not have a webhook set: `getUpdates` does not work while
a webhook is active (https://core.telegram.org/bots/api#getupdates).
Firmware update by command is not done yet; it waits for a hardware
test of rollback on the board.

### Settings
`SettingsEditor` keeps what an admin changed in `pw_journal/settings_v1`. A
change is used at once, also on the screen, and survives a restart and a new
firmware. A setting that was not changed follows the firmware. The change is
saved first: when that fails, nothing changes and the answer says so. Every
answer shows all values and marks the changed ones with «змінено тут».

`/maintenance` is for work on the wiring. In the pause nothing is posted or
edited in the channel, but measurements, the journal and the answers to admins
go on. The pause survives a restart. After it the channel gets the current
state, and an evening message or a warning that is still due.

An evening message that was not sent today goes out at once when the new time
has already passed.

### Outage journal
`/outages` reads the journal (`power_core/outage_journal`). It holds the last
64 outages in the `pw_journal/outages_v1` NVS blob, so it survives a restart,
and it is written only when the power goes off or comes back. A failed write
is repeated after 1, 5 and then every 30 minutes, until it succeeds.

- An outage means that all three phases are off, the same as «Світла немає»
  in the channel. One phase with power ends it.
- Days begin at midnight in Kyiv. An outage over midnight counts for both.
- The bot keeps the journal, so nothing is recorded while Telegram is off.
- While the board itself has no power, it cannot see changes. If the power
  came back in that time, the outage ends when the board sees it.
- A younger journal says when it began.

### Day and week report
`/today` and the evening message (`day_report`) have the same text. A
phase that shows 0 V lowers the average. `/week` shows the last 7 days.

The lowest, highest and average voltage of every day (`voltage_week`) is saved
once an hour in `pw_journal/voltage_v2`. A restart loses at most the readings
since then. The time without power comes from the journal.

`/quality` shows the readings below and above the limits in percent. Every
reading is compared with the limits of its own time, so new limits do not
change the past. A phase without power is not "below".

`/events` (`voltage_events`) shows the start, the end, the phases and the worst
value. An event begins and ends by the same rules as the alert in the channel,
but without its pause of 10 minutes. Finished events are saved in
`pw_journal/events_v1`. When the board restarts during an event, only the part
after the restart is shown.

### Messages that are sent once
The evening message and the warning before a planned outage are separate from
the message about the power state: they are not edited and do not use the
delivery record. The day or the start of the outage is saved in `pw_journal`
before the message is sent, so it is never sent twice. After a failure this
message is missing.

### Voltage chart
`/chart` sends a picture with three phases and the time in Kyiv. Every point
is the average of 12 minutes (`voltage_day`), so a short dip is not visible.
An empty place means no readings, for example a power cut. The scale is
160–280 V, and a value outside of it is drawn at the edge.

The points are kept in memory only: after a restart the chart begins again.
The picture is about 180 KB and is drawn while it is sent. The channel message
waits for that time, up to 40 seconds.

`/export` sends the same points as `voltage.csv`: the start of every point in
UTC seconds and in Kyiv time, and the voltage of three phases. An empty cell
means no readings.
