# Ping monitor

Host policy only. No target probes or real packets sent. Three consecutive completed replies or timeouts confirm reachability/unreachability. Local errors, lost network and stale observations become unknown, not unreachable. Monotonic sample timestamps reject duplicates and old observations. Default freshness: 90 seconds. These are initial development defaults, not hardware-qualified. ICMP failure must never be interpreted as power loss or an outage. ICMP adapter must verify session identity, stop on link loss, wait for completion before reuse and exclude local failures from timeout counts. Telegram notifications remain disabled until transport and delivery semantics are qualified.

A gap longer than freshness resets confirmation counters even without an intermediate tick. Fresh samples after the gap require a new complete confirmation series.
