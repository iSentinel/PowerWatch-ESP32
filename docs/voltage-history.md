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
