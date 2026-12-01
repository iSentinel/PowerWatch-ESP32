# Local management
The offline status projection accepts coherent snapshots from existing
owners. It validates the configured meter identity, qualified network
admission, publication and measurement freshness, voltage bounds and
confirmed state. Individual unavailable phases use a sentinel distinct
from measured zero; no forecast or failed network request implies zero.
Service phases expire after four seconds and resource snapshots after
60 seconds. These preliminary limits do not establish actual service
health. The independent schedule cache supplies forecast only, using
the same monotonic clock sample. The status type has no raw configuration,
IP addresses, account IDs, tokens, URLs or arbitrary log strings. The
caller owns the source snapshots and cache during projection. No HTTP
listener, authentication, persistence, credential handling or automatic
activation is included. Physical measurements and runtime wiring remain
unqualified. This model intentionally does not claim inferred outages.

## Offline JSON response (schema 1)
The serializer uses a fixed allowlist of fields and enum literals, with
integer uptime milliseconds, numeric voltage to one decimal place or
null, resource byte counts or null, independent service phases and
forecast mode/slot/UTC interval end. A 768-byte caller buffer is enough
for the specified types. Insufficient capacity returns zero and clears
the first byte; the caller must not send a failed serialization.
Unknown enum values map to unknown. A non-ready network suppresses
measurement fields; emergency mode suppresses forecast interval end.
Consumers must use a representation that preserves uint64 uptime
precision if needed. No arbitrary text is serialized. This is an
offline response contract, not an HTTP route, listener, authenticated
session, live status collector or configuration endpoint.

## Offline dashboard
A synchronous HTML sink emits a compact, responsive Ukrainian page
from the same typed diagnostic snapshot, using fixed labels and numeric
formatting only. No scripts, external assets, forms or active content.
Voltage unknown is displayed as "--", measured zero as "0.0".
Forecast is explicitly distinct from measurement, with no time claim
in the first page. Memory counts are bytes. The page is a snapshot,
not a live-updating dashboard. Failed sink output must be discarded.
The fixture checks nesting, language, field text, missing values,
absence of external/active content and a bounded output size under
4096 bytes. Browser visual acceptance, HTTP framing, authentication,
runtime snapshot ownership and deployment remain open.
