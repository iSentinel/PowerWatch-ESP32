# Heartbeat adapters — host policy only

Reviewed 2026-11-30:
- https://healthchecks.io/docs/http_api/
- https://ping.svitlobot.in.ua/rules (section 08)
- https://ping.svitlobot.in.ua/faq (section 20)

Healthchecks: initial UUID-only success and explicit /fail endpoint. Unknown health sends neither. Health means the explicitly configured check's observed condition; device heartbeat is not evidence of mains presence. Require expected HTTP status and response before acceptance (HTTP 200 / OK); exact two-byte OK recognizer implemented in the GET adapter without retaining a response body; host QA passed, real transport validation pending. No project auto-creation or management API.

SvitloBot: opt-in, owner-confirmed direct mains supply only. A backup-powered or unverified endpoint cannot send heartbeat in the default implementation, consistent with current rules for endpoint devices. The official homepage mentions other sensor-backed scenarios, but the current formal rules prohibit backup-powered endpoints; do not enable exceptions without clarification from service support. Do not publish the channel key. Initial heartbeat-only endpoint; no channelPingOff or timetable writes. Explicit key syntax restricted to ASCII alphanumerics, underscore, hyphen; actual owner key compatibility not yet verified.

Each heartbeat has a conservative 60 s minimum interval, including failed attempts and first send after cold boot. The dispatch controller now enforces the per-service throttle before handing work to the transport. Before activation, test time resets, duplicate writers, configuration, and both real power transitions with an authorized test channel. No live service calls, keys, or production changes.

## Cardless core: live qualification at the HTTPS worker

A started GET worker now requires a non-null boot-lifetime, nonblocking,
thread-safe external qualification callback. It must independently
attest current authorization, trusted time and transport qualification;
the worker additionally checks STA readiness and clock plausibility.
The gate is rechecked at submission, after acquiring the shared outbound
lease, before SDK initialization and around each asynchronous perform.
Revocation stops further performs and prevents acceptance of a successful
result, but cannot retract a request already sent. Cancellation remains
cooperative and cleanup must succeed. The external power-check bridge
requires that callback; null remains denied. There is still no qualified
time authority provisioned or actual network activation. The SvitloBot
response contract remains unqualified and blocked by dispatch.

## Qualified time integration fixture

The same HTTPS adapter is exercised with a callback backed by the
existing QualifiedTime owner and synthetic independently verified time
evidence. A request spanning the five-minute evidence lifetime stops
before the next asynchronous perform. Authority revocation, revision
change and local clock drift invalidate the lease and require new
evidence; a missing owner denies SDK initialization. These are
mock-SDK tests, not a source authentication mechanism. Production must
provide an independently qualified, thread-safe time owner; SNTP alone
does not satisfy this contract.

## HTTPS worker source-level host fixture

The production transport_worker.cpp is linked with separate mock
FreeRTOS notification/task functions, station/clock readiness and a
bounded GET stub. The deterministic fixture executes queued work
through the actual worker entry and mailbox; the mock stops the loop
at an empty notification. It tests startup denial, one-shot callback
binding, task-create failure, queued qualification/Wi-Fi/clock
revocation, cancellation, shared outbound contention, successful
completion and terminal cleanup failure. No network call, actual RTOS
scheduling or hardware TLS is exercised. These results complement,
rather than replace, the real cross-thread mailbox and asynchronous
SDK adapter fixtures.

## Immutable qualification callback binding

The transport worker now requires each submission to name the same
callback supplied at its successful boot-lifetime start. A null or
different callback is rejected before queueing, even when both would
currently return true. The two power-check bridges forward the caller's
callback explicitly; the old default-null path remains denied.
This is function identity binding, not proof of the callback's authority
or a guarantee that it checks all current configuration and evidence.
Previously queued work still depends on the original callback's live
revocation and cooperative cancellation. A new callback cannot replace
it during the current boot. Source-level worker fixtures verify missing
and mismatching callbacks without making a network request.

## Shared qualified clock owner (host qualification)

A default-off boot-local QualifiedClockOwner serializes the existing
QualifiedTime policy using a nonblocking atomic flag. A competing
read or evidence update returns false without invoking its reader
or modifying the current lease. The caller supplies a bounded local
clock/authorization reader, sampled inside the ownership boundary;
failed reads invalidate the lease. Explicit terminal revocation is
independent of contention and denies future observations and reads.
A check already returned cannot be retracted, so the network adapter
must continue to recheck admission. Source authentication, current
authorization and coherent evidence remain obligations of the caller.
The fixture tests concurrent contention and revocation with real host
threads; it does not start SNTP, install an authority, change the
system clock or enable external network activity.

## Bounded local clock capture

The target clock service now brackets its seconds-resolution wall
clock read with two esp_timer_get_time samples. Negative or regressing
monotonic values, out-of-range UTC and capture spans exceeding 10 ms
are rejected; the output is cleared on failure. The monotonic midpoint
is used for the existing plausibility check. The new read_local_time
API can also be used by an independently authorized time owner.
This bounds the sampling window, not wall-clock accuracy, and neither
authenticates SNTP nor detects all concurrent wall-clock changes.
The 10 ms threshold is provisional pending ESP32 scheduling measurements.
Host fixtures exercise exact threshold, invalid values and signed
64-bit timer limits; actual target timing remains unqualified.

## Authenticated-source admission boundary (offline)

The external-time sample adapter takes an already authenticated
millisecond UTC estimate, its local monotonic capture instant,
authority/revision, sequence and uncertainty. It aligns the estimate
to a fresh local capture, rejects samples older than 1000 ms and
adds rounding and provisional capture/drift allowances before passing
the result to QualifiedTime. It rejects wrong scope, clock disagreement,
overflow and excessive uncertainty. The owner still enforces replay
and expiry. The adapter is not a source authenticator: setting verified
is reserved for the independent qualified source owner.
The 1 ms capture allowance and 1 ms per second elapsed allowance are
development assumptions requiring measurement; source uncertainty must
include acquisition and transport bounds. No clock adjustment, SNTP
promotion, key provision, new protocol or network request is added.

## Single-capture verified-sample ingress

QualifiedClockOwner::observe_sample aligns a source sample and admits
it using one coherent local clock read within its existing nonblocking
ownership boundary. Invalid or unavailable reads and invalid samples
invalidate the visible lease. Contention does not invoke the reader;
terminal revocation and sequence checking retain their previous
semantics. This avoids requiring two separately sampled monotonic
timestamps to coincide. The tests exercise replay, invalid samples,
recovery, concurrent contention and revocation during capture.
Source authentication and hardware time acquisition remain unqualified.

For a future network source, evaluate standardized NTS (RFC 8915)
including its initial certificate validation requirements, client
resource cost and key lifecycle. ESP-IDF's SNTP synchronization is
not a substitute for authenticated NTS. Do not introduce a custom
wire protocol or disable certificate checks to bootstrap time.
References:
- https://www.rfc-editor.org/rfc/rfc8915.html
- https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32/api-reference/network/esp_netif_programming.html

No particular server, credential or trust anchor is selected here.

## Candidate local authenticated time: RFC 8573

NTS remains a potential standalone internet solution; it needs NTS-KE,
certificate bootstrap, AEAD and client resource qualification. For a
private LAN, RFC 8573 AES-128-CMAC authenticated NTPv4 is a smaller
candidate supported by chrony when compiled with an appropriate crypto
backend. Proxmox inspection found chrony 4.8; no server or key was
configured. RFC 8573 authenticates the NTP header and extension fields;
the deliberately restricted candidate accepts only a fixed 48-byte
header, 4-byte network-order key ID and 16-byte tag (no extensions).
The new primitive uses mbedTLS CMAC and constant-time comparison,
not a custom cryptographic implementation. The public RFC 4493 test
key is only used by independent OpenSSL/native mbedTLS QA fixtures.
The SDK CMAC option is default off and is enabled in the isolated
local-hybrid compile-only job. No source is activated. MAC verification
alone does not qualify time: origin matching, single-use request state,
server synchronization/dispersion, NTP era, delay bounds, clock
bootstrap, key lifecycle and physical tests remain required.
References: https://www.rfc-editor.org/rfc/rfc8573.html ,
https://chrony-project.org/doc/latest/chrony.conf.html .

## Restricted NTP response estimate (offline)

The response parser consumes a header that must already have passed
MAC verification. It checks NTPv4 server mode, normal leap indicator,
stratum 1..15, nonzero matching origin, bounded local RTT, supported
UTC era, chronological reference/receive/transmit timestamps, and
nonnegative root delay. It converts NTP seconds across the 2036 era
wrap using the explicitly supported 2026..2037 UTC range. The estimate
uses server transmit time plus half the entire measured RTT and a
conservative uncertainty budget: root distance, half RTT and a
provisional 12 ms local capture/quantization margin. No symmetric
path assumption, key or network operation is needed for this test.
Leap-pending responses are deliberately rejected. This is a limited
candidate, not a complete NTP client: full fractional timestamp order,
source accuracy, authenticated peer and single-use request ownership,
bootstrapping, elapsed clock drift and transport capture must be
qualified before accepting real time. Host fixtures cover 18 rejects
and era rollover; no verified flag or time authority is produced.

### Native link and exact timestamp ordering follow-up

The first native CMAC CI failed at linkage because the pinned
constant_time.h declares mbedtls_ct_memcmp without C++ linkage
guards. The call now uses the original C symbol via extern "C";
no replacement comparison is introduced. Native CI must confirm
the repair. NTP timestamp ordering and server-processing-time
checks now retain all 32 fractional bits before conversion to
milliseconds, including a crossing of the seconds boundary.
Host QA includes sub-millisecond reversed order and processing
delay just above/below the RTT bound. No runtime activation.

## Authenticated NTP single-attempt session (native QA candidate)

NtpSession binds one private IPv4 peer, key ID, key and source revision
at construction; default disabled. It emits at most one outstanding
client request, with a nonzero unique origin in a boot-local sequence
starting at a caller-supplied random base. Its minimum attempt spacing
is provisionally 60 seconds. A response consumes the attempt even on
failure; exact datagram size, configured peer and port 123, live
admission, deadline, CMAC, origin and time checks must all pass before
an ExternalTimeSample is returned. A clock regression or origin
counter exhaustion locks the owner. The retained key is zeroized on
destruction; caller copies and eventual secure provisioning are
separate responsibilities. Cross-boot replay resistance depends on
qualified fresh entropy and unique origins across sessions. The
caller must provide actual received socket identity, current same-LAN
admission and bounded send/receive timestamps; the class itself does
not open sockets or adjust clocks. No production server or credential
is configured. Native fixtures use only public test material and
test replay, wrong peer/port, malformed size, cancellation and limits.
Target and native cryptographic execution remain pending CI.

## SvitloBot response contract review — 2026-12-05

Public FAQ updated 2026-11-28 (questions 05, 20, 41 and 44):
https://www.svitlobot.in.ua/faq

The API distinguishes successful completion (200) from queued work
(202); clients must consider the endpoint-specific response body.
The public FAQ does not provide a canonical positive channelPing
body schema or exact token. It documents a one-minute per-device
heartbeat interval, a channel-wide two-per-45-second limit, and 429
on excess requests. A one-shot explicit outage endpoint exists but
requires reliable outage evidence; it remains outside this candidate.

Upstream andrewjswan/svitlobot commit
36d1a96004356e198e3c1253d4fd2d1fba80149d, packages/svitlobot.yaml,
uses capture_response: false and passes the HTTP code and duration
to its state handler. This is not proof of a canonical success body.
Historical upstream ESPHome issue 5945 contains a 2024 example of
HTTP 200 carrying a channel-not-found error. It is historical evidence,
not a claim about the current status-code implementation.

Current QA keeps SvitloBot denied by RuntimeSupervisor and the
TransportMailbox; the pure controller cannot acknowledge a 2xx
as successful even with a generic exact-body flag. Regression covers
200/202/204, rejection status, 429 retry spacing, server error spacing,
and direct supervisor/mailbox denial with synthetic values only.
No live HTTP calls, real keys, production channel changes or
channelPingOff are performed. Before activation obtain a documented
endpoint-specific acknowledgement schema or authorized private
test-channel observations; confirm supported supply topology, exact
identity and rate limits. Do not treat a generic HTTP 200 as delivery.
