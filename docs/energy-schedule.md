# Energy schedule policy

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
