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
