# Energy schedule policy

## Two parts
The ESPHome firmware shows a real schedule. It uses only the files
`json_stream` (checks the JSON piece by piece), `outage_mirror` (takes one
group from the file), `outage_plan` (next change and texts),
`outage_fetch` (download) and `schedule_worker` (repeats the download).
Their source is a public copy of the DTEK Kyiv schedule kept by
volunteers, not an interface of DTEK itself. Damaged JSON, a changed file
format, a failed update at the source, or a missing or repeated hour rejects
the whole file, and the previous schedule stays.

This part does not use the cache described below. The cache hides a
schedule 15 minutes after its last download. The public file has a date on
every day, so a lost connection does not make today's hours wrong, and the
last schedule stays on the screen until its day is over.

The rest of this page describes the earlier model that works without a
source. It is not connected to any firmware.

## Earlier model
Schedule predictions are separate from measured voltage and reachability.
They must never update the outage engine, Telegram event sequence, or
Healthchecks supply state. DTEK describes address-specific schedules
and possible emergency deviations; a group alone may not identify a
current schedule. See https://www.dtek-kem.com.ua/ua/shutdowns and
https://www.dtek-kem.com.ua/ua.

The provider-neutral input is a local configured scope (provider and
opaque location identity), publication time, validity window and at most
96 sorted, non-overlapping half-open UTC intervals. Gaps and explicit
unknown intervals are not assumed on. Scheduled on/off and possible off
are predictions only. Emergency mode suppresses scheduled intervals;
it does not assert a measured outage. Invalid input clears the output.
The caller supplies independently trusted time, not merely SNTP
plausibility. The initial conservative policy allows a 72-hour horizon
and 15-minute receipt age, and rejects clock drift exceeding five
seconds relative to monotonic elapsed time. Future windows can be
stored but are not projected before their start. No fixed Kyiv UTC
offset or assumed 24-hour local day is used. Provider normalization must
establish correct timezone, publication and scope before admission.

This is a pure host-qualified model, not a YASNO or DTEK API client.
Source formats, access terms, actual address/group resolution, update
replacement and UI remain open. No actual provider data or network
request is used by the implementation or tests.

## Revision and cache policy
A single synchronous cache is permanently bound to one configured scope.
Only an externally qualified normalized response can replace its record.
Older publication timestamps are rejected; conflicting content with
the same timestamp suppresses the view until a strictly newer qualified
publication. Identical qualified refreshes may renew receipt freshness
but cannot bypass the publication age bound. A failed update hides the
view while retaining the last revision for comparison. Clock loss,
expiry and explicit invalidation hide the view; monotonic rollback
locks the instance. All data is RAM-only. No cross-boot rollback
protection, authenticated provider client or multi-source merge is
provided. A live adapter must establish that a response is current
rather than a replay; receipt freshness alone cannot prove that.

## Bounded civil-time conversion
The initial Europe/Kyiv profile supports only 2026 and 2027 under the
currently observed IANA rules: UTC+02:00 in winter and UTC+03:00 in
summer, last-Sunday March/October transitions at 01:00 UTC. The caller
can provide an explicit matching offset to disambiguate the fall fold.
A missing spring hour, ambiguous fall time without offset, invalid
calendar date and unsupported year are rejected. This is a versioned
rule snapshot, not a general timezone database or a prediction of
future legislation. Update and requalify it if timezone rules change.
The independent host oracle compares every hour of both years and
transition boundary cases against Python system zoneinfo. Normalize
provider end-of-day 24:00 to the next calendar date explicitly; the
converter itself rejects hour 24. See https://www.iana.org/time-zones
and https://www.timeanddate.com/time/change/ukraine/kyiv?year=2026.

## Source qualification boundary
Public DTEK Kyiv material confirms that schedules can be address-specific
and emergency orders can supersede schedules. The public website and
customer bot do not by themselves establish a stable machine API.
No documented, supported YASNO/DTEK machine contract has been verified
for this increment. Do not infer endpoint schemas or use private
customer information. Provider adapters remain disabled pending
format and access qualification.

## Local interval normalization
The provider-neutral LocalFeed intermediate carries full civil dates for
the validity window and each interval, plus independently normalized
publication UTC. It converts both endpoints before applying the existing
UTC ordering, bounds and scope policy. Tests cover 23-hour and 25-hour
days, distinct repeated-hour offsets, preserved gaps, rejected ambiguous
times and overlapping UTC intervals. No assumption of 24 equal hours,
automatic midnight rollover or provider-specific field names is made.
The conversion uses an additional bounded interval array on the stack;
actual target stack use must be qualified before activation.

## Schedule display model
A separate presentation projection reads the scoped cache and renders
Ukrainian forecast-only labels, provider name and the end of the current
known interval (not a confirmed switching time). An explicit date and
UTC offset distinguish repeated autumn hours. Unknown, stale and
emergency states omit the interval end. Unsupported dates omit the time.
The reverse converter round-trips the existing zoneinfo fixtures and
rejects dates outside the local 2026–2027 profile. No measured voltage,
GPIO, outage or heartbeat state is changed. This is not yet connected
to the LCD or PNG renderer.

## Rolling timeline
A cache-qualified timeline starts at the current UTC second and covers
48 consecutive 30-minute elapsed intervals (24 hours, not a local
calendar day). A bucket is assigned a planned state only if every
second is covered by that same known state. Multiple known states
produce mixed; any unknown, gap or coverage outside the validity
window produces unknown. Emergency or stale/invalid data produces no
timeline start and all unknown buckets. The source publication age
limit is also enforced at projection time; renewing receipt freshness
does not extend that limit. This is a pure UI input, not rendered or
connected to a live provider. Future scheduled cells do not guarantee
that the source will remain fresh or the schedule will remain valid.

## Independent GEEK schedule raster
A single-owner screen projection captures the display status and rolling
timeline from the same cache and clock sample. The independent
135x240 RGB565 renderer shares the voltage screen's bounded band and
glyph primitives, using at most eight scan lines per call (2160 bytes
of caller-provided pixel storage). Four rows of twelve cells represent
successive six-hour spans with relative elapsed labels. The known
interval end includes date, time and explicit offset. Unknown/stale
or emergency states hide the end and use unknown cells, never a
measured-state assertion. Five preliminary colors distinguish planned
on/off, possible off, mixed and unknown. Three synthetic full-screen
pixel hashes, all cell colors, bounds/guards and glyph coverage are
checked independently. No actual screen switching, provider traffic
or hardware acceptance in this increment.

## Opt-in LCD diagnostic page
The LCD driver shares its existing single DMA band and transfer-completion
latch between voltage and schedule rendering. A default-off Kconfig
option POWERWATCH_SCHEDULE_PREVIEW adds an unavailable-only third page:
long press cycles pattern, voltage, schedule, pattern. Short press
retains the backlight behavior; enabling the backlight redraws the
selected page. The default build retains the original two-page cycle.
No synthetic schedule, cache, provider client, clock service or storage
is initialized. This is a diagnostic path, not live schedule activation.
CI verifies default-off and compiles an opt-in variant, without flashing.
Physical button, color, clipping, readability and timing checks remain.

## YASNO candidate daily format (offline)
Candidate references requiring independent source verification:
- https://static.yasno.ua/kyiv/outages
- https://grids.dtek.com/media-center/press/kiiv-perekhodit-do-grafikiv-vkliuchen-elektroenergii-yak-voni-pratsyuvatimut/
- https://github.com/denysdovhan/ha-yasno-outages/blob/main/agents.md

The repository does not retain verified retrieval evidence establishing
a machine schema or a specific HTTP response from these references.
The typed YasnoDay intermediate is a provisional local contract,
not a verified provider response schema. Its statuses and minute
offsets are synthetic fixture inputs. Expected scope is
resolved externally; both midnight dates and publication UTC must be
supplied. Only an applies day with exactly 24 elapsed hours is mapped
from minute offsets. Waiting/unknown status rejects; emergency returns
unknown supply projection regardless of supplied slot contents.
Explicit not-planned and definite slots are forecast-on and forecast-off;
gaps and unknown remain unknown. Planned DST days reject until provider
minute semantics are qualified. End 1440 maps to next midnight.
No weekly fallback, inferred address/group, JSON parser, network access,
credential or live adapter is implemented. Failed normalization must
invalidate the cache in any future caller. Official access/schema
qualification and source freshness remain prerequisites.

## Coherent multi-day offline batch
The batch adapter accepts one to three contiguous normalized days
sharing an exact scope and one publication timestamp, with the first
day containing receipt time. It limits the combined interval count
to 96 and horizon to 72 hours. No future-day waiting or emergency
record is merged with planned intervals; a standalone current-day
emergency is accepted. A failed batch clears the entire output.
Cache integration uses the existing qualified replacement path,
including monotonic admission, stale/conflict rejection and hiding
the view on failure. Rollover at midnight needs no fabricated data.
Independent per-day revisions cannot be represented by a single
publication timestamp; changing the batch window at an unchanged
revision also conflicts. Both require a separately qualified contract
rather than silently taking the newest timestamp. The additional
bounded Schedule and interval arrays are stack allocations; target
stack sizing remains open. No HTTP or actual provider data.

## Offline schedule configuration profile
PWES version 1 is a 24-byte configuration record: magic bytes 0–3,
version 4, enabled flag 5, provider 6, reserved zero 7, local scope
identity 8–15 (little endian), refresh seconds 16–19 (little endian),
and CRC32 20–23 over the first 20 bytes. Disabled is canonical zero
scope and zero cadence. Enabled requires a recognized provider, nonzero
local scope and a provisional 60–600 second refresh interval; actual
polling must honor provider limits and backoff. CRC detects corruption,
not authenticity. No address, URL, credentials, storage writer or
provider startup is included. An explicit admission predicate also
requires opt-in, qualified source contract, resolved scope, trusted
time and qualified transport. These booleans are caller obligations,
not established qualification. The profile is an offline configuration
foundation for future local management.
