# Voltage history: offline RAM foundation

VoltageHistory is a fixed-capacity, boot-local, single-owner ring
of measured three-phase observations. Capacity is limited to 120
records. Missing phases have a cleared validity bit; a valid zero
is distinct from a missing reading. Invalid, future, stale or
non-increasing observations are rejected. The freshness ceiling
is four seconds. Oldest records are overwritten when full and
readers receive a value copy in chronological order.

At a regular five-second observation interval, 120 records span
approximately ten minutes. This is not a time retention guarantee.
The host ABI size is 1936 bytes for 120 records (2048-byte host
budget); the target ABI and runtime stack/heap impact remain
unqualified. The module allocates no dynamic memory or storage.

The caller must supply qualified observations for one configured
meter and serialize access. There is no authenticated source/boot
binding, persistent journal, event delivery, clock synchronization
or runtime integration in this increment. History cannot infer
mains failure from missing measurements. A future source change
must start a new history scope. Optional SD persistence, rotation,
power-loss recovery, export and hardware acceptance remain open.

Host checks cover empty/full rings, 10000 inserts, partial phases,
valid zero, timestamp order, freshness boundary, invalid values
and bounded memory. Strict C++17 and full Host QA PASS.

## Binary record and valid prefix inspection

The 24-byte v1 little-endian record carries PWH magic/version,
boot-local milliseconds, three decivolt fields, validity mask,
reserved zero and CRC32 over the first 20 bytes. No ABI padding.
CRC32 detects accidental corruption, not authenticity or durable
commit. Source and boot scope must be established separately.

The in-memory prefix inspector reports clean, partial, invalid or
out-of-order tails. It stops at the first bad record without scanning
for a new magic sequence. It does not modify any file. The supplied
buffer and its bounds are the caller's responsibility. Host QA
against the actual repository headers covers all 192 single-bit
corruptions, all 73 prefix lengths of three records, duplicate
timestamps and corrupted middle records. Full Host QA PASS.

Next: bounded streaming reader, explicit journal boot/source header,
optional persistence and retention, interrupted-write recovery
qualification, and independent hardware acceptance. No SD mount,
truncation, file write or runtime activation in this increment.

## Bounded streaming inspection

HistoryStream accepts arbitrary fragments within an explicit total
byte limit. It retains a single incomplete 24-byte record and
returns the count, last timestamp and tail classification of the
valid prefix. Finish is idempotent and further input is rejected.
On invalid input, corrupt records or non-increasing timestamps,
the stream stops permanently. The received count is the number
of bytes admitted in input chunks, not the number of validated
bytes; use valid_bytes for the validated prefix length.

Host ABI size is 80 bytes (128-byte host budget); no target RAM
claim. All 5256 combinations of prefix length and fragment size
match the existing in-memory inspector, with additional fault
cases and full Host QA PASS. This is still a pure in-memory
inspector, not file I/O or a journal recovery transaction.
Next: explicit boot/source header, bounded reader integration,
optional persistence and physical interruption qualification.

## Explicit journal segment scope

HistoryHeader is a 24-byte little-endian v1 header: PWJ magic and
version, record length 24, three reserved zero bytes, configured
private IPv4 source, nonzero 64-bit boot ID and CRC32 of bytes 0–19.
The decoder rejects unsupported versions, nonzero reserved fields,
invalid scopes and corrupt headers. A matching expected meter and
boot ID qualifies only the header's local consistency, not device
authentication. Each segment must have its own caller-supplied scope;
the generation and persistence of boot identity remain open.

Strict C++17 and full Host QA PASS. All 192 single-bit corruptions,
wrong meter/boot, reserved fields and uint64 bounds tested. Next:
streamed header-plus-record inspection with a bounded file reader.
No physical SD I/O, recovery mutation or runtime activation.

## Combined bounded segment inspection

HistorySegment combines the expected meter/boot header with the
existing record stream. Records are not admitted until the header
matches. An incomplete or rejected header yields zero valid bytes.
After a matched header, the valid prefix includes the header and
complete validated records. Partial, corrupt and out-of-order records
remain distinct. Oversized or null input stops inspection. Finish is
idempotent; input after termination is rejected.

The caller supplies the total byte limit and expected source/boot
scope. Host ABI size is 152 bytes (192-byte host budget). Strict
C++17 and full Host QA PASS, including 9312 fragment/prefix cases.
This is an offline inspector, not a filesystem reader, repair action
or proof of source authenticity. Next: bounded file-reader contract,
optional persistence and independent physical qualification.

## Bounded read-only file adapter

inspect_history_file takes a caller-owned FILE stream at the start
of a stable segment, expected meter/boot scope, and declared extent
from 24 bytes through 1 MiB. It requests at most 256 bytes per read,
never requests bytes beyond the extent, and distinguishes early EOF,
I/O error, rejected data and invalid input. Stdio can internally
buffer ahead; extent_complete means the requested extent was read,
not that physical EOF was established or the journal is valid.
Inspect both the I/O result and segment header/tail classification.
An I/O error can leave a previously validated prefix, which is not
permission to repair the file.

The adapter does not open, close, truncate, seek, mount or modify
storage. Host temporary-file fixtures exercise exact and short
extents, partial records, invalid scope/header and limits; a Unix
write-only stream fixture verifies read failure. Strict C++17 and
full Host QA PASS after fixing a test deleter compiler warning.
Actual SD filesystem stability, file size acquisition, task
latency, stdio overhead, rotation and recovery remain unqualified.

## Logical extent observation

The seekable caller-owned read-only stream adapter observes its logical
size using fgetpos/fseek/ftell/fsetpos, preserving the position on
successful extent observation. inspect_sized_history_file requires a
stream at offset zero, checks the initial 24-byte to 1 MiB extent,
inspects that extent, and observes the size again. Unavailable, invalid,
unchanged and changed extent states are distinct from the reader's I/O
and journal validation results. The stream remains at the resulting read
position. A size observation may clear EOF; callers must inspect the
returned result instead of relying on stream flags.

Unchanged size is not a stable-file guarantee: same-size modifications,
replace races and concurrent mutation remain possible. The caller must
exclude writers throughout. No repair or authorization is implied.
Strict C++17 and full Host QA PASS on temporary host files, including
growth between separate observations, position preservation, invalid
extent and partial record classification. No SD filesystem or target
stdio behavior qualified. Next explicit optional storage owner/lifecycle
and rotation policy.

## Optional history retention advice

HistoryRetention is disabled by default. The pure policy recommends
append, new segment, inspection required or no space. Initial bounds
are a segment limit of 1 MiB and a logical free-space reserve of 4 MiB.
A new segment requires room for the header and first record; append
requires one record. Subtraction-based bounds avoid overflow.
Existing segments must have a complete matched header, clean record
tail, consistent record count and unchanged observed size.

These are recommendations only. No file creation, deletion,
truncation, repair or write admission is implemented. A null
inspection is not proof that a file is absent. A caller must
independently qualify the current source/boot, exclusive file
ownership, fresh space observation and monotonic record timestamp.
Logical byte accounting does not bound filesystem allocation,
metadata or write amplification. The reserve is provisional.
Strict C++17 and full Host QA PASS. Next: storage lifecycle,
owner-bound observations and allocation/retention qualification.

## Offline inspection ownership

HistoryInspectionOwner models a single-task, default-disabled inspection
lifecycle. An enabled instance binds one expected meter/boot scope and
admits only one outstanding claim. Completion checks instance identity,
sequence and scope. A non-complete inspection latches faulted state;
there is no automatic fault reset. Disable is allowed only when idle,
and the sequence is retained across disable/enable.

This is not a thread-safe mutex or filesystem lease. The caller must
serialize all calls, keep the owner alive for all claims, and supply the
result from the corresponding inspection. Claim fields are not
authenticated; the result itself is not bound cryptographically or by
a storage handle to the claim. No permission to mount, write, repair,
delete or rotate storage is provided. No runtime integration.
Strict C++17 and full Host QA PASS; stale/foreign claims, disabled
default, scope mismatch, busy disable and fault latch tested.
Next: source-bound inspection result and actual owner/task lifecycle
qualification, without automatic recovery.

## Owner-executed scoped inspection

The offline single-task owner now performs the bounded file inspection
itself with its stored scope, instead of accepting an externally
constructed inspection result. A valid active claim and caller-owned
stream are required. Rejected claims do not advance the stream.
A wrong header scope, incomplete segment or unavailable stream
latches the fault state. The boolean return indicates claim consumption,
not a clean inspection; callers must inspect the returned result.

Real temporary-file fixtures replace the synthetic completion tests.
Strict C++17 and full Host QA PASS. The caller still owns stream
lifetime, read-only access, writer exclusion and serialization.
The model provides no task mutex, filesystem lease, authenticated
claim, mount, write, repair or SD operation. Next: task ownership
and read-only runtime admission qualification.

## Read-only coordination model

HistoryReadCoordinator serializes enable, disable and owner-executed
inspection with a nonblocking std::mutex acquisition. A busy inspection
returns without advancing the caller's stream. Completion reports that
the owner consumed the operation, not that the journal was clean.
Faulted inspection owners remain unavailable without automatic reset.

Strict C++17 and full Host QA PASS. Twenty rounds of eight concurrent
host fixture calls cover completed and busy outcomes, alongside
default-disabled lifecycle, wrong scope and fault latch tests. Each
thread supplies its own temporary file and result object. Callers must
not concurrently access those objects elsewhere. The model does not
exclude unrelated filesystem writers, establish a storage lease, or
bound the time spent in a synchronous read. The header has not been
linked into an ESP32 runtime task. No physical SD operation or firmware
activation. Next: target-specific lifecycle and stack/time qualification.

## Capacity and target compile probe

A host fixture now checks the largest complete segment at the 1 MiB
logical limit (1,048,560 bytes including header, 43,689 records), a
16-byte partial tail at exactly 1 MiB, and rejection of a 1 MiB + 1
byte file without record reads. Five optimized x86 host runs took
25.699–25.944 ms per clean inspection. Unoptimized full Host QA
reported 94.585 ms. These are observations, not portable latency
limits or SD throughput. Host ABI coordinator/result sizes: 72/96
bytes. GCC -O2 reports a 560-byte static frame for inspect_history_file,
not the total nested stack or a target task budget. Stdio and mutex
implementations can consume additional resources.

The isolated history-target-compile CI job uses the pinned ESP-IDF
container's Xtensa C++ compiler on a compile-only translation unit.
It checks provisional object sizes and emits individual compiler stack
usage records. Native compilation of the probe PASS; target CI
pending. The object is neither linked nor executed nor distributed
as firmware. No FreeRTOS task timing, high-water mark, filesystem
exclusion, physical SD I/O or runtime activation has been qualified.

## Target compiler evidence and incremental reader

Exact ddf3893 CI 49090033563 completed all six jobs successfully.
The ESP-IDF 5.5.6 Xtensa compiler (GCC 14.2.0) reported individual
static frames of 528 B for inspect_history_file, 48 B for record
decode, 48 B for extent observation and 272 B for the compile probe.
Provisional coordinator and result object bounds passed. These frames
describe the earlier implementation; they are not a measured combined
task stack or a runtime high-water mark.

HistoryReadSession now advances at most one 256-byte requested chunk
per step. It preserves parser state across calls; the synchronous
adapter drives the same session to completion. While active, the
result is provisional (invalid_input is the initial state, not a
terminal error until active is false). The caller retains exclusive
access to a stable, correctly positioned stream for the session's
entire lifetime. Terminal calls perform no additional I/O. Neither
the chunk bound nor the session API bounds blocking fread latency or
stdio read-ahead. No task scheduling, filesystem exclusion, storage
mount, repair or physical SD operation is implemented.

Strict C++17 session tests and full Host QA PASS, including the
maximum-extent fixture, boundary fragments, early EOF, corrupt data
and terminal no-op. Host session object is 232 B. The isolated
target probe adds a provisional 320 B session-object budget;
native compile PASS, new target CI pending. Next review target
frames and design a task-owned incremental lifecycle with explicit
stream lifetime and cancellation semantics. No runtime activation.

## Explicit incremental cancellation and sized session

Exact 8c03319 CI 49090743936 completed all six jobs. Xtensa GCC
14.2.0 reported a 592 B static frame for the synchronous reader
(previously 528 B), 272 B for the probe, and 48 B each for extent
observation and record decode. The 320 B session object bound passed.
These are historical individual compiler frames, not runtime stack
usage or total nested stack.

HistoryReadSession now reports in_progress explicitly while active,
superseding the earlier provisional invalid_input convention. Its
single-owner cancel operation terminates the session between steps
without more I/O. SizedHistoryReadSession composes initial extent
observation, incremental record inspection and final extent
observation. Cancellation keeps the diagnostic prefix but does not
observe a final extent, qualify a complete segment or permit repair.
The synchronous sized adapter drives the same session to termination.

Seven cancellation boundaries (before any record read through six
chunks), terminal idempotence, normal completion, and retention
classification PASS. Full Host QA PASS including maximum extent.
Host objects 232 B (reader) and 344 B (sized session). Native compile
probe PASS; target probe adds provisional 448 B sized-session
budget and cancellation symbol check. Target CI pending.

No cross-thread cancellation, interruption of blocking stdio,
stream ownership transfer, filesystem exclusion or physical SD I/O.
The caller must keep the stream alive and exclusive for the entire
session. Next: explicit task-owned stream lifetime and target
resource review, with no automatic restart or device activation.

## Owned read-only stream lifecycle

Exact dc12ba3 CI 49092988503 completed all six jobs. Xtensa
GCC 14.2.0 reported individual static frames of 352 B for
SizedHistoryReadSession::step, 720 B for the synchronous sized
adapter, 208 B for the coordinator probe, 416 B for the cancellation
probe and 48 B for record decode. Object bounds passed. These
are historical compiler observations, not measured task stack usage.

HistoryReadTask is an independent single-task, one-shot model.
It takes exclusive ownership of a caller-provided already-open
read-only stream using a move-only RAII handle. On normal completion,
cancellation or failure, the session is destroyed before closing the
stream. Explicit completion reports fclose status; a failed close
is faulted, not completed. Destruction of an unfinished object
releases the handle without publishing a completed inspection.

Strict C++17 and full Host QA PASS. Linux fixtures check descriptor
closure after completion, each of seven cancellation boundaries,
invalid/partial input and abandonment; null input is rejected.
The host object is 472 B. Native compile-only probe PASS; provisional
640 B object budget and owned lifecycle symbol added to Xtensa CI.
Close failure has not been independently injected; temporary fixtures
are update-mode streams used only for test preparation and reading.
The caller must supply an exclusive read-only stream in actual use.
No actual task, mount, storage writer, physical SD I/O or firmware
activation. No guarantee against blocking stdio or filesystem
mutation by unrelated code. Next: target evidence and scheduling/
cancellation latency contract before any runtime integration.

## Close-error qualification

Exact bbffd55 CI 49096542102 completed all six jobs. Xtensa GCC
14.2.0 emitted individual static frames of 544 B for the owned
lifecycle probe, 656 B for the cancellation probe, 496 B for the
coordinator probe, 352 B for the sized step and 96 B for the sized
session constructor. Object bounds passed. These are not total
nested stack or runtime high-water measurements.

The glibc-only host fixture injects EIO through a synthetic read-only
fopencookie stream close callback. Ten cases cover clean completion,
seven cancellation boundaries, invalid scope and abandonment.
Explicit termination with a failed close is faulted even when the
inspection itself is clean. Terminal operations and destruction
never repeat the close. Abandonment cannot report its close result.
Strict C++17 and full Host QA PASS. Non-glibc hosts skip this fixture;
actual target stdio/SD close behavior remains unqualified.

Next: caller-driven scheduling policy and monotonic deadline checks.
No runtime integration, file repair, physical SD access or activation.

## Caller-driven history step scheduling

HistoryStepSchedule is a boot-local single-owner timing policy, not
a FreeRTOS worker. It reserves at most one step per decision with
a caller-selected nonzero minimum interval and elapsed-time budget.
The first step may run immediately; missed intervals do not create
a backlog. The deadline is exclusive, and backwards clock observations,
invalid timing parameters, explicit cancellation and expiry are terminal.
The owner calls finish when its task has terminated and must act on
stop decisions without issuing another read.

Strict C++17 and full Host QA PASS, including timing boundaries,
clock regression and uint64 wrap rejection. A temporary-file task
fixture with virtual 5 ms spacing and 12 ms budget takes exactly
three 256-byte steps, cancels and releases the stream. Another fixture
completes all seven chunks and closes normally. These are deterministic
virtual-time observations, not measured latency or throughput.
A deadline is checked only between calls and cannot interrupt a blocking
read, seek or close. No task creation, physical SD access or runtime
integration. Native compile-only probe PASS; target object budget
64 B and compile symbol check pending CI.

Next: review target evidence and bind scheduling decisions to a
single task-owner service interface with explicit terminal outcomes.
Actual FreeRTOS stack and latency remain unqualified.

## Single-owner read service

Exact d3f72a2 CI 49107693532 and b0155d9 CI 49107938134 each
completed all six jobs. The latter Xtensa compile probe reported
a 32 B static frame for the schedule probe; its 64 B object budget
passed. These are compile-time observations, not runtime task usage.

HistoryReadService composes the one-shot owned stream task and
monotonic step schedule. All calls must be serialized by its owner.
Each tick can initiate at most one chunk; wait or terminal calls
initiate none. Terminal state and stop reason are distinct from the
underlying inspection and close result. A failed close is faulted
even after a clean inspection or deadline cancellation. Invalid
timing cancels a successfully initialized task without record reads;
initial extent observation may already have performed seeks.

Strict C++17 and full Host QA PASS. Tests cover seven-step completion,
100 repeated equal-clock ticks, deadline cancellation after three
chunks, explicit cancellation, clock regression, invalid timing,
missing and partial inputs, and terminal stability. Two additional
glibc close-EIO scenarios check service completion and expiry:
twelve total injected closures pass. Host service object 536 B.
Native compile-only probe PASS, provisional 768 B target object
budget and target symbol check pending CI.

The supplied clock is sampled before a call; the service cannot
interrupt stdio, prove a hard wall-clock deadline, or detect an
overrun during the last call. No actual task, stream acquisition,
filesystem lease, physical SD I/O or firmware activation.
Next: review target evidence, specify task dispatch ownership and
clock/latency observation, then qualify target execution separately.

## Measured dispatch and terminal timing qualification

Exact 89b70f2 CI 49112645576 completed all six jobs. Xtensa
reported a 624 B static frame for the service probe, 352 B for
the sized step and 96 B for its constructor. Object bounds passed.
These are compiler observations, not actual task stack usage.

HistoryReadDispatch owns the service and samples a supplied boot-local
monotonic clock before and after each service tick. It reports last
and maximum observed call durations. Completion is qualified only
when the service completes and timing remains valid. Completion at
or beyond the exclusive elapsed-time budget is not qualified, even
if all records were read successfully. Backwards clock observations
before or after a tick invalidate timing. Active sessions are cancelled
on timing failure, and terminal dispatches cannot issue more reads.

Host tests cover normal completion, final-step expiry at or beyond
the deadline, active overrun, clock regression, wait/cancel timing
and expiry before the first chunk. Strict C++17/full Host QA PASS;
host dispatch object 584 B. Native compile-only probe PASS;
provisional 896 B target object budget and symbol check pending CI.

This remains a cooperative, single-owner adapter. It does not
interrupt blocking I/O or prove a hard real-time deadline. The start
timestamp must precede construction; constructor and post-observation
cleanup durations are not included in last/max tick duration.
Clock callbacks must not throw or reenter the adapter.
No actual FreeRTOS task, physical SD access or firmware activation.
Next: review target evidence and qualify task identity, clock adapter,
and lifecycle/latency instrumentation in an isolated target harness.

## Owner identity and signed timer adapter

Exact 27cade6 CI 49115680892 completed all six jobs. Xtensa
reported a 656 B static frame for the dispatch probe, 352 B for
the sized step and 96 B for its constructor. Object bounds passed.

HistoryTaskAdapter is a single-owner host model accepting a nonzero
caller-provided identity and signed microsecond clock. Foreign identity
calls do not read the clock or access dispatch state. Negative and
regressing raw clock values, including within one millisecond, latch
a clock error. Active dispatch is cooperatively cancelled; a completed
inspection is diagnostic only after clock failure. Owner diagnostic
results propagate clock_error consistently with qualification.
Milliseconds are truncated; the raw microsecond regression check is
independent of that conversion. A zero owner cancels the initial
service without reading records; initialization may still seek.

Strict C++17 and full Host QA PASS after the final clock corrections.
The host fixture uses the existing esp_timer.h mock declaration and
scripted signed samples. Host object 616 B; native compile-only probe
PASS, provisional 960 B target object budget and symbol check pending.
No actual TaskHandle_t lookup, task creation, cross-task synchronization,
task lifetime or clock hardware qualification. The caller must serialize
all calls and maintain the owner identity for the object's entire lifetime.
No physical SD operation or runtime activation.

Next: isolated SDK task-identity/clock adapter and lifecycle evidence,
with no storage activation. Actual target stack high-water and latency
remain unqualified.

## Isolated SDK task identity and clock integration

Exact 76d6927 CI 49118022749 completed all six jobs. Xtensa
reported a 736 B static frame for the identity adapter probe,
352 B for the sized step and 96 B for its constructor.
The 960 B adapter object bound passed.

HistorySdkTask binds the owner to xTaskGetCurrentTaskHandle at
construction and samples the signed esp_timer_get_time clock.
It rejects a negative initial clock and a raw clock regression
before the first step, even within one millisecond. Foreign
callers cannot poll, retrieve results or sample the stack.
Owner-only stack_high_water forwards uxTaskGetStackHighWaterMark
using ESP-IDF's byte units. Calls must be serialized; the original
task must remain alive and construct/destroy its own adapter.
The identity comparison is not synchronization or a lifetime lease.

Strict C++17 and full Host QA PASS using scripted mock SDK calls.
The mock 2048 B high-water value is not a hardware measurement.
Host adapter object 632 B. An isolated ESP-IDF project builds only
its main component archive with the actual SDK headers and checks
the three SDK symbol references. Native object-only probe PASS;
actual SDK archive CI and the provisional 1024 B object budget
remain pending. No linked application, task creation, storage
activation, physical SD access or firmware flash is required.
Next: review real SDK compile evidence and define isolated runtime
task lifetime/stack/latency acceptance without storage activation.

## Isolated memory runtime fixture

Exact 1c6e4aa CI 49120667902 passed all six jobs, including the
actual ESP-IDF archive-only build. References to current task,
ESP timer and stack high-water APIs were verified. The actual SDK
probe reported a 640 B static frame; SDK poll, result and stack
observation frames were 48, 32 and 32 B respectively. These are
individual compiler frames, not measured runtime stack usage.

The isolated QA archive now includes run_history_memory_fixture.
It executes in the caller's task with a 1,560-byte synthetic
read-only memory stream and no filesystem mount, networking or
persistent storage. The clean case completes seven chunks, the
cancel case stops after two chunks, and the corrupt case rejects
record 30 after 29 valid records. At most 128 polls are permitted;
the requested 10 ms delay is rounded to at least one RTOS tick.
The provisional gates are elapsed time below 2 s, maximum observed
tick duration at most 50 ms and remaining stack at least 2,048 B.
The elapsed observation covers stream acquisition through destruction;
fixture preparation is outside it. These cooperative gates cannot
interrupt blocking stdio. The caller must provide sufficient stack
and a live task. No task is created by the fixture.

Strict C++17 and full Host QA PASS with the scripted mock SDK.
Three expected outcomes and three rejection gates (stack, latency,
missing owner) passed. Mock timer and stack values are not target
measurements. Actual SDK compilation of the added memory fixture,
including fmemopen availability, is pending CI. No linked application,
target execution, flash, physical SD access or production changes.

Next: review target archive evidence; qualify isolated executable
and actual task execution separately with approved test environment.

## Isolated executable link qualification

Exact 85e975e CI 49121523689 passed all six jobs, including
the actual SDK memory fixture archive. The compiler reported
2,192 B for run_history_memory_fixture, 176 B for drive, 96 B
for prepare and 32 B for expected. These individual static frames
do not establish the nested task stack or runtime high-water.

The isolated tests/history_sdk_compile project now has an app_main
that reports clean, cancel and corrupt cases independently and
emits a single overall PASS/FAIL marker. It runs all cases even if
one fails. A provisional 8,192 B main-task stack is requested via
the isolated sdkconfig.defaults. No production project changes.

Native entry-point test and full Host QA PASS; mocked outcome tests
verify both overall markers and all three case invocations. CI
now checks the isolated configuration, links its ELF, verifies
app_main and memory-fixture symbols, and records size and SHA256.
The isolated ELF is not uploaded or executed; no flash, network
setup or persistent storage access is requested by the fixture.
Actual target link evidence is pending. The mock entry output
does not qualify real timing or stack results.

Next: review isolated link evidence, then qualify task execution
only in a separately approved and available target test environment.

## Isolated ELF link evidence and transcript checks

Exact d2562ea CI 49123559832 completed all six jobs. Its isolated
ELF linked with app_main and run_history_memory_fixture symbols.
SHA256:
56495912fe37b1d1ae1ba13ab2cf286c0ddc350f032177c54bb168c7fcb13952
The size report was text=146989, data=52828, bss=372333,
total=572150 bytes. These section totals do not represent the
file size, flash consumption or runtime heap. The report and
app_main static frames were 80 and 32 B. No execution occurred.

The offline tools/verify_history_runtime.py checker accepts a
single extracted five-line ASCII transcript, with LF or CRLF
and a final newline, bounded to 4096 bytes. It requires the exact
header, ordered clean/cancel/corrupt PASS rows and overall PASS.
It checks 7/2/3 steps, 1..128 bounded polls with case-specific
minima, remaining stack 2048..8192 B, elapsed below 2 s and
maximum tick at most 50 ms, including millisecond rounding
consistency. Duplicate/missing/malformed lines fail closed.
The caller must preserve the original unedited serial capture
separately. This is only a format and threshold checker, not an
authentication, provenance or hardware acceptance mechanism.
It cannot verify that the transcript came from the linked ELF.

Four focused unittest methods, including negative subcases and
CLI exit status, and full Host QA PASS. No SDK or runtime changes
are needed for the checker. No flash, storage activation, execution
or production mutation. Actual task execution and stack/latency
measurements remain pending a separately qualified environment.

## Offline RAM history CSV export

Exact 3b5eb8a CI 49124473666 passed all six jobs, including the
transcript checker and isolated ELF link regression. Actual target
execution remains unqualified; no physical device or SD operation
is attempted. Independent offline export work proceeds in parallel.

history_csv.hpp provides a bounded schema-1 page serializer for the
existing RAM ring. Each standalone CSV page contains its header and
up to 16 oldest-first records, with private meter IPv4, caller-supplied
boot ID, boot-local observed_ms and three decimal voltage fields.
Measured zero is 0.0; unavailable phases are empty fields. There
is no UTC conversion or source authentication. The caller must hold
a stable, exclusively accessed, qualified history for the whole export.
Offsets cannot survive ring changes and are not persistent cursors.
Failure returns zero bytes and an empty C string when possible;
the caller must never transmit any buffer contents after failure.

The provisional page buffer is 1536 B including the NUL terminator.
Independent Python CSV parsing and C++17 fixtures cover all 120
retained records after ring wrap, eight pages, maximum uint64
values, measured zero/missing phases, empty history, invalid scope,
invalid rows and exact capacity/one-byte-short rejection.
Full Host QA PASS; native compile-only probe PASS; Xtensa CI pending.
No HTTP route, Web UI activation, persistent file access or device flash.
Next: qualify immutable export snapshots and page consistency before
considering authenticated route integration. Actual FreeRTOS/SD
qualification remains a separate open gate.

## Immutable RAM export snapshot

Exact bd30401 CI 49125700070 completed all six jobs. Xtensa
reported individual static frames of 48 B for the CSV probe
and 176 B for the page serializer. No runtime measurement.

HistoryExportSnapshot owns a const copy of the bounded RAM ring
and its caller-qualified scope. It is noncopyable and exposes
only const page reads. No source reference is retained.
The owner must exclude writes while constructing the snapshot;
the constructor is not a synchronization primitive. Later ring
updates and caller scope changes cannot affect the frozen pages.

Strict C++17 and full Host QA PASS. The fixture freezes 120
retained records, then completely replaces the source ring
before each of eight page reads (960 subsequent appends);
every page remains byte-identical to its initial value.
Empty snapshots, invalid scope, offsets and insufficient output
capacity are also checked. Host snapshot object 1952 B; native
compile-only probe PASS and provisional 2176 B target bound
pending CI. This memory is additional to the live ring and
output buffer. No actual task, HTTP route, filesystem access
or firmware activation. Next: bounded single-owner export
session, snapshot lifetime and admission revalidation before
any route integration. Source authentication, synchronization
at capture, target RAM and actual runtime remain unqualified.

## Bounded offline export session

Exact 24c85c3 CI 49127272607 completed all six jobs. Xtensa
reported a 2016 B static frame for the snapshot compile probe,
and 176 B for the page serializer. The snapshot size bound passed.

HistoryExportSession owns one immutable snapshot and reuses
ReadSession for trusted connection, principal and policy revision
binding, enabled/local/TLS/reader admission and an exclusive
5000 ms boot-local lifetime. Calls must be serialized, and the
caller excludes writes during snapshot construction. Pages are
generated sequentially, with no arbitrary cursor and no restart.
Generation failure, denial or clock rollback closes the session.
After the last page, the snapshot object is destroyed in place;
the final page remains eligible for use only after revalidation.
Explicit close retires the session. The inline memory reservation
is not freed or securely erased by optional reset.

The separate send_allowed check revalidates caller-supplied
evidence; it neither owns nor binds output bytes, nor confirms
network writes. The caller must discard output on denial, retain
the correct buffer and manage the transport. No listener, route,
transport or authentication mechanism is added.

Strict C++17 and full Host QA PASS: eight frozen pages, all
seven peer-evidence mutations before generation and before use,
deadline boundary, rollback, empty history, invalid scope,
denied admission, short buffer and terminal no-restart.
Host session object 2032 B. Native compile-only probe PASS;
provisional 2304 B target object bound pending CI.
Next: review target evidence and qualify the offline page
consumer contract and workspace lifetime before any live route.
No runtime, SD or production activation.
