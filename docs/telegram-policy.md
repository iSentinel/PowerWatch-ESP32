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
