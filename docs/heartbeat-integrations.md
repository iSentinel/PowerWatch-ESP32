# Heartbeat adapters

The ESPHome firmware sends the Healthchecks signal: `health_ping` has the
rules and `health_worker` sends it, see `esphome/README.md`. SvitloBot is not
connected in any firmware. The Healthchecks signal has not been tried on a
board or with a real check yet. The notes below are from the earlier review.

Reviewed 2026-11-30:
- https://healthchecks.io/docs/http_api/
- https://ping.svitlobot.in.ua/rules (section 08)
- https://ping.svitlobot.in.ua/faq (section 20)

Healthchecks: initial UUID-only success and explicit /fail endpoint. Unknown health sends neither. Health means the explicitly configured check's observed condition; device heartbeat is not evidence of mains presence. Require expected HTTP status and response before acceptance (HTTP 200 / OK); exact two-byte OK recognizer implemented in the GET adapter without retaining a response body; host QA passed, real transport validation pending. No project auto-creation or management API.

SvitloBot: opt-in, owner-confirmed direct mains supply only. A backup-powered or unverified endpoint cannot send heartbeat in the default implementation, consistent with current rules for endpoint devices. The official homepage mentions other sensor-backed scenarios, but the current formal rules prohibit backup-powered endpoints; do not enable exceptions without clarification from service support. Do not publish the channel key. Initial heartbeat-only endpoint; no channelPingOff or timetable writes. Explicit key syntax restricted to ASCII alphanumerics, underscore, hyphen; actual owner key compatibility not yet verified.

Each heartbeat has a conservative 60 s minimum interval, including failed attempts and first send after cold boot. The pure throttle is not yet wired to the transport or scheduler. Before activation, enforce it at the actual dispatch boundary and test retry behavior, time resets, duplicate writers, configuration, and both real power transitions with an authorized test channel. No live service calls, keys, or production changes.
