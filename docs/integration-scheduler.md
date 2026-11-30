# Integration scheduling policy

First host-only increment. All services are disabled by default. One single-owner scheduler for SvitloBot, Healthchecks, Custom URL and Ping. Each has independent interval, retry state and round-robin arbitration. Network and trusted time gates are conservative for now, including Ping. Transport timeout 10 s; cancellation does not release ownership until the transport acknowledges resource cleanup. A hung transport blocks new requests rather than stacking TLS allocations. Backoff 1 s to 300 s; longer server Retry-After is honored without truncating. No live network requests, secrets, or endpoint implementation yet.

Next: bounded ESP HTTP Client adapter with certificate bundle, explicit HTTPS policy, no automatic redirects, strict response cap, cancellation acknowledgement, per-service semantic tests and fake endpoints. Later separate local-only ICMP from TLS time gate.
