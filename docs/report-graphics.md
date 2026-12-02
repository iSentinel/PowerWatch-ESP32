# V5 report graphics foundation

The first independent encoder emits standard noninterlaced four-bit indexed
PNG with 1–16 RGB palette entries, filter 0, and a zlib stream of stored
DEFLATE blocks. Maximum dimensions are 800 x 600. Callers supply one row
of palette indices and a streaming byte sink. Scratch arrays total 1206
bytes (800 indices and a 406-byte block); actual stack use includes
call frames and must be measured on target. No heap or full framebuffer
inside the encoder. Output at maximum dimensions is below 260000 bytes;
stored DEFLATE trades file size for predictable RAM.

PNG chunks carry CRC32, zlib carries Adler-32, odd-width padding is zero.
Row/sink failure returns false and the caller must discard partial output.
Callbacks must honor the provided spans and consume bytes synchronously.
The independent host fixture checks chunk order, CRC, zlib decoding and
exact odd-width pixels, maximum dimensions and failures. Fixtures are
temporary. This is not yet a V5 chart renderer, SD writer or media upload.

## Provisional three-phase report
The 720 x 480 layout draws three separate L1/L2/L3 panels with fixed
0–400 V scales, latest-value labels, compact uppercase Ukrainian glyphs
and distinct trace colors. The borrowed immutable model accepts 2–120
equally spaced samples, each with three tenths-of-a-volt integers or an
explicit missing sentinel. Invalid range rejects the model. Unknown
samples break the trace and the latest missing value is shown as -- В.
Real zero is distinct from missing; no outage classification is inferred
by the renderer. Time is ordinal only (no invented timestamps).
Each row is rendered directly into the encoder's existing index array.
The font covers only fixed report vocabulary, not arbitrary Ukrainian
text; final design and full typography require review. The synthetic
fixture checks exact decoded pixel SHA256, gap isolation, zero/max,
latest missing value, glyph coverage, row guards, invalid input and an
all-missing maximum sample model. No SD access or network.

## Exact stream size
The stored-block encoder emits a deterministic byte count:
87 + 3 * palette entries + height * (18 + ceil(width / 2)).
The provisional report is exactly 181551 bytes when successful.
The size calculation does not establish success of a sink or authorize
a network request. Partial output must still be discarded. This supports
future bounded Content-Length planning without a full PNG buffer.
Host fixtures check actual byte counts, including odd and maximum
dimensions. The diagnostic target links the rejected report call only;
it does not render or publish a report at boot.

## Elapsed-time axis
Optional borrowed elapsed-second offsets start at zero, strictly
increase, and span at most seven days. An explicit positive maximum
connection gap is required in this mode. X coordinates reflect elapsed
time, not sample order; long gaps are not interpolated. Same-column
adjacent samples within the gap limit draw a vertical segment, avoiding
division by zero; subpixel gaps cannot be resolved visually. Footer
labels are elapsed HH:MM:SS (up to three hour digits), not clock times.
Ordinal reports preserve the previous golden image. This model does
not collect history, associate samples with an epoch, or access storage.

## Offline photo body preparation
The sendPhoto body builder uses a fixed multipart boundary, numeric
negative chat ID, fixed Ukrainian caption and image/png file part.
It copies at most 120 samples and elapsed offsets (1200 bytes of
arrays) to keep both passes stable; caller must supply a stable model
during snapshot creation. A first PNG pass scans for boundary collision
and checks byte count before any external sink output. The second pass
streams the identical image, without buffering a full PNG.
This trades CPU for predictable memory. The size helper computes
Content-Length only for the successful stream. Failure leaves a possibly
partial output which must be discarded. Tests independently parse
MIME and verify the embedded PNG golden pixels. No HTTP request,
token, editMessageMedia or delivery state changes. See
https://core.telegram.org/bots/api#sendphoto.

## Offline media edit body
A positive message ID selects an editMessageMedia body with chat_id,
message_id, fixed InputMediaPhoto JSON (attach://photo and Ukrainian
caption) and a matching PNG attachment. Zero selects sendPhoto.
Both modes use the same boundary scan and immutable snapshot.
IDs are bounded to the conservative 52-bit range. Independent MIME
fixtures verify fields, attachment reference, exact sizes and identical
PNG pixels. The caller must bind the method and IDs to a valid pending
transaction; no live HTTP path or edit permission is supplied here.
See https://core.telegram.org/bots/api#editmessagemedia.

## Independent media delivery chain
A host-qualified chain uses the typed DeliveryOwner and a fresh measured
voltage projection. A timed report must match meter, boot, latest event,
latest observation time and all three rounded latest values. It copies
the bounded model before persisting pending. Earlier sample provenance
is not established by these checks; the producer must own stable input.
Identical model data within the same event are deduplicated in RAM.
Confirmed absent/partial events may be acknowledged without a report;
a later confirmed return uses the existing create/edit policy.
The mock driver checks committed bytes and streams actual multipart.
Failure or uncertain reply preserves pending for reconciliation; verified
429 persists cooldown. This independent path has no automatic startup,
actual source, real NVS wiring, read-only preflight or HTTPS media
transport. Boundary scan or sink failure after pending is uncertain.

## Independent forecast PNG
The 720x320 four-bit schedule report is generated from one synchronous
qualified ScheduleCache owner and one clock sample. It captures the
forecast projection and rolling timeline before writing any output,
shows the provider, current predicted status, beginning of forecast
and known interval end in Kyiv civil time with explicit UTC offset.
The 48 cells cover 24 elapsed hours, not a calendar day. Unsupported
local dates suppress the timeline. Expired or emergency data suppress
the dates and use unknown cells. The footer explicitly identifies
forecast rather than measurement. The legend is explanatory only.
The encoder emits exactly 121071 bytes on success, using the existing
bounded row and stored-block arrays. Three independent decoded-pixel
golden fixtures cover planned, expired and emergency states; glyph
coverage and failed sinks are checked. Existing voltage report layout
and pixel goldens remain unchanged. This is a separate synchronous
report, not a combined voltage report or Telegram delivery path.
The caller owns the cache during snapshot creation; freshness is
evaluated at capture, not continuously during rendering or later use.

## Bounded boot-local history projection candidate

A pure C++ producer projects 2–120 immutable timestamped points from
one configured private meter and one boot scope to the existing timed
V5 model. Missing observations and invalid phases remain missing;
a valid measured zero is distinct. Invalid numeric values, scope
mismatch, future/stale latest timestamps, nonincreasing or subsecond
colliding elapsed offsets and a gap hidden by second quantization
reject the entire projection. It permits a conservative extra visible
gap due to quantization. The latest timestamp must be within the
explicit 1–15000 ms age budget. Scope and timestamps are supplied by
the caller, not authenticated by this projection. No live collection,
ring buffer, SD persistence, real Telegram media wiring or UI changes.

## Boot-local bounded history ring candidate

A synchronous, noncopyable owner holds 120 points for a fixed meter and
boot. Append rejects mismatching scope, invalid measured values,
future/stale samples, regressing accepted clock and timestamps spaced
less than one second apart. Full capacity or span exceeding seven days
evicts the oldest records. Explicit missing points stay missing.
Snapshot copies ordered data into caller-owned fixed storage and
requires two or more points and latest age at most 15000 ms. The
projection still applies its own quantization and gap checks.
The buffer is volatile; it neither authenticates observations nor
synchronizes concurrent access. At a five-second cadence it covers
approximately ten minutes, not seven days. Longer retention requires
a separately designed sampling/aggregation policy or storage.
Memory is fixed but target placement and peak stack remain unqualified.
No worker activation, SD write or external requests are introduced.

## Shelly snapshot history adapter (offline)

The adapter maps a copied BoundMeasurement to one history point.
A measured point keeps its original observed_ms, never the repeatedly
updated published_ms; the ring rejects duplicate measured timestamps.
An explicitly missing observation with a fresh publication produces
a missing point at the publication time, never synthetic zero volts.
The adapter requires explicit current admission, matching meter,
nonzero caller-supplied boot scope, unlocked state, publication age
at most four seconds and measured age at most fifteen seconds.
It rejects inconsistent/future timestamps and invalid numeric values.
A future single owner must enforce bounded collection cadence
(including repeated missing publications), verify the boot identity,
recheck current network admission, and qualify target memory.
No actual worker or external integration is activated by this adapter.

## Default-off history collection scheduler (offline)

An explicit opt-in single synchronous owner checks at most once per
5000 ms, with no catch-up burst after a delayed call. A fresh measured
point preserves the source observation timestamp; duplicate/older
points are skipped rather than re-timestamped. An unavailable,
nonadmitted, mismatching or invalid input produces a missing collection
marker at the current attempt time, not measured zero or inferred
outage. A delayed measurement predating a recorded missing marker
is conservatively rejected. The caller owns the current snapshot and
boot scope. A monotonic clock regression across step/snapshot calls
latches collection and snapshot admission off until a new owner.
No actual task, GPIO, network, SD persistence or media send is enabled.
Target memory placement and live observation provenance remain open.

## Compact history ring storage

The ring stores meter and boot scope once, not in every entry.
Each private entry retains the original three float values, timestamp,
phase validity bits and received flag. Snapshot reconstructs the
existing public HistoryPoint representation without quantization or
a changed projection contract. Host regression includes exact values,
missing flags, negative zero and invalid-phase payload roundtrip.
A compile-time 4096-byte budget covers the ring object on all builds;
actual target size, allocation placement and stack peak still require
separate qualification. The caller-owned full snapshot remains large.

## Direct bounded report projection

The ring and collection owner now project directly into caller-owned
HistoryProjection using a synchronous immutable-source reader. A
single HistoryPoint is reconstructed per iteration; no HistoryWindow
copy or second full projection is required. The original array input
uses the same projection engine. Failure clears output, including
partially constructed samples. The caller must serialize access and
provide stable storage for the output during rendering. Host tests
compare 502 rolling/wrapped snapshots, missing values and time offsets,
reject hidden quantized gaps and expired data, and exercise clock
latching through the collection owner. No runtime activation or actual
device stack measurement is implied.

## Default-off target history diagnostic

The explicit POWERWATCH_HISTORY_QA option links a one-shot synthetic
collector and direct projection with fixed static storage. It records
two synthetic measured samples and one missing marker, verifies the
timed model and streams the real PNG to a bounded byte-count sink only.
There is no file output, real observation, network, or live worker
activation by this diagnostic. Repeated entry is rejected. Host QA
executes the exact diagnostic and rejects repetition; target CI checks
that the entry point is absent by default and linked in the opt-in
compile-only job. This is not physical runtime/resource acceptance.

## Opt-in live local history collection

POWERWATCH_HISTORY_LIVE depends on the existing explicit LOCAL_HYBRID
option and is default off. The monitor loop calls a separate synchronous
owner only in this build, independently of LCD page/backlight. It creates
one static, bounded collector after a running admitted local monitor,
captures its existing Shelly snapshot at most once per five seconds,
checks local-target admission before and after capture, and uses a fresh
monotonic timestamp after capture. The RAM-only random scope label is not
an authenticated or durable boot identifier and is not exported.
Admission loss records a missing marker, not measured zero; clock
regression latches collection off. There are no extra RPCs, tasks, media
sends or persistent writes. The default and HA-only ELF checks exclude
the entry point; local hybrid CI checks that it is linked. Hardware
execution and resource measurements remain pending. The live owner does
not yet publish or expose its collected history.

## Boot-local minute aggregation (offline)

A single fixed-size owner aggregates validated points for an immutable
meter/boot scope into monotonic 60000 ms intervals. Each phase retains
minimum, maximum, sum in tenths of a volt and valid sample count.
Total points and explicit missing observations are counted separately;
measured zero is valid, absent phases are not averaged as zero.
Accepted points must be at least 1000 ms apart, bounding each minute
to 60 entries and each phase sum to 240000. A new accepted minute
returns the preceding nonempty bucket once; no empty intermediate
minutes are manufactured. The open bucket can be copied but is not
a finalized interval. This is a volatile aggregation primitive, not
a durable delivery queue. A future storage owner must handle dropped
closed buckets, reset, session identity, time mapping and persistence.
No integration with live collection, SD writes or external requests.

## Minute history record schema 1

72 bytes, explicitly little-endian, independent of compiler struct layout:
PWMH magic at 0, schema 1 at 4, zero reserved at 5..7, IPv4 at
8..11, reserved at 12..15, boot scope uint64 at 16, aligned
monotonic minute start uint64 at 24, points/missing uint16 at 32/34,
three 10-byte phase records starting at 36 (min/max uint16, sum
uint32, count uint16), reserved at 66..67, CRC32 IEEE at 68..71
over bytes 0..67. Missing phase uses 65535/65535/0/0.
The decoder requires canonical flags, private scope, nonzero boot,
minute alignment, bounded counts and realizable extrema and sum.
Independent Python struct/zlib fixtures test byte parity, every
single-bit mutation of two records and CRC-resealed invalid fields.
A record per minute would require 103680 bytes/day before filesystem
overhead. CRC detects accidental damage, not authenticity. Boot
labels and monotonic timestamps are not durable UTC identity.
The codec has no SD access or atomic-write guarantee.

## Read-only history recovery prefix scanner

The streaming scanner accepts arbitrary chunk boundaries, one explicit
meter/boot scope and a positive record-count limit. It validates each
72-byte record and strictly increasing minute starts, allowing gaps
without inventing missing minutes. It reports the count and exact
byte length of the verified prefix and distinguishes clean EOF,
partial final record, invalid record and configured limit exhaustion.
It latches the first error and does not resynchronize or skip a corrupt
record even if valid bytes follow. A partial tail is not proof of a
power loss; CRC cannot establish authenticity or detect loss of an
entire valid suffix. No file is truncated, rewritten, mounted or
repaired by this scanner. Host fixtures exercise every byte-prefix
length of four records across four chunk sizes, all single-bit
mutations of an interior record and scope/order/limit rejection.

## Sequential history writer contract (mock only)

A noncopyable synchronous owner loads a bounded, clean record stream
for one explicit meter and boot scope. Partial/corrupt files are
rejected without repair. Append checks exact expected length and last
record, writes one canonical record, flushes, verifies exact new
length and reads back identical bytes before advancing its count.
Invalid input and capacity exhaustion do not write; ambiguous I/O
failure latches the owner and prohibits retries in that instance.
The Store must provide exclusive access and synchronous operations.
This does not detect arbitrary concurrent interior mutation or prove
physical durability. A new owner can inspect a clean stream but cannot
infer delivery of a failed operation from prior RAM state. No real
filesystem, card, mount, automatic truncation or runtime connection.

## Linux temporary regular-file qualification

The host-only fixture adapts an anonymous tmpfile descriptor to the
writer contract using fstat, pread, sequential write and fsync. It
checks reload with a new owner, then injects a 17-byte incomplete
record. The writer rejects the existing partial file and the read-only
scanner reports the exact three-record prefix; no truncation occurs.
This is a Linux regular-file integration fixture, not a production
adapter, FAT filesystem qualification or physical power-loss test.

## Borrowed regular-file VFS adapter

HistoryFileStore adapts an exclusively owned, already opened regular
file descriptor to HistoryWriter. It does not open, mount, create,
close, truncate, delete or repair files. The caller must provide a
suitable read/write descriptor, no buffered stdio and exclusive
ownership. It checks file type and exact size, checks representability
of offsets in off_t, never seeks past EOF for reads, requires full
read/write results and calls fsync. Short I/O or ambiguous errors
are not retried by the writer. ESP-IDF v5.5.6 FAT VFS source registers
read, write, lseek, fstat and fsync and reports regular file mode
for file descriptors (components/fatfs/vfs/vfs_fat.c). The adapter
avoids a dependency on pread in target FAT VFS. Host integration tests
exercise real anonymous files, offset boundaries, invalid descriptors,
pipes and directories. Target compilation and physical FAT/media
qualification are separate; no SD mounting or activation is added.

## Bounded boot-local history segment policy

The pure segment planner groups aligned minute records by
start_ms / 86400000 within one meter/boot scope. It accepts a verified
cursor (last record and count), distinguishes initial create, append,
rotation and rejection, and permits skipped segments without creating
synthetic records. Each full segment is at most 1440 records or
103680 bytes. It rejects mismatching scope, duplicate/regressing time,
invalid records and impossible cursor counts. The caller must establish
the cursor from a fully verified file and enforce exclusive ownership.
These are boot-relative days, not Kyiv civil dates. No filenames,
filesystem operations, cross-boot joining, retention or deletion are
implemented by this policy. Host tests cover every within-day append,
day rollover, multiple skipped days and uint64 boundary.

## SD history mount lifecycle (mock only)

One synchronous owner accepts one explicit opt-in attempt after a
qualified clean metadata probe. A denied opt-in performs no operation.
A failed probe or ambiguous mount/unmount locks the owner; a successful
unmount closes it permanently. The caller must confirm every file is
closed before unmount. There is no implicit destructor I/O or retry.
The driver must mount an existing filesystem without format and own
the bus exclusively. Host fixtures cover admission, mount failure,
unmount failure and close ordering. This is a policy, not physical
card detection, mount execution or filesystem repair.

## GEEK SDMMC/FAT adapter (target compile candidate)

The board adapter exposes a single synchronous mount owner, gated by
explicit admission and a successful nonzero-capacity metadata probe
with successful host deinitialization. A boot-global claim prevents
a second physical mount attempt even with a new owner. It uses the
existing GEEK pin map, 1-bit SDMMC and 10000 kHz, fixed /pwhist VFS
prefix, two open files, real disk status checking and
format_if_mount_failed=false. It does not create a directory or file
and never formats, partitions, repairs, deletes or retries a failed
mount/unmount. The caller must own the SD bus exclusively and confirm
all descriptors closed. The metadata result is not proof of unchanged
card identity or filesystem health. No call is added to app_main or
the live collector. The ESP-IDF v5.5.6 convenience mount API has cleanup
paths whose physical success cannot be inferred from the return alone;
all failures are terminal for this boot. Target compilation is not
physical FAT or power-loss acceptance.
