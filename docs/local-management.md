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

## Offline read route policy
The only successful plans are exact GET / and GET /api/v1/status.
Disabled, non-local, non-secure or unauthenticated admission is denied
before evaluating paths or producing a response body. Other methods
and unrecognized paths are rejected; no decoding, query handling,
redirects, configuration actions or filesystem lookup is supported.
Admission flags must originate in a separately qualified listener and
authentication owner, never from client headers or query parameters.
The pure body dispatcher independently checks admission and calls
the HTML or JSON renderer. A false return means discard partial output.
The plan status codes and content types are not a complete HTTP
implementation. Future listener qualification must enforce exact raw
target/method semantics, bounded requests, secure sessions and
no-store/security headers, as well as correct error framing.

## Bounded diagnostic snapshot handoff
One publishing owner supplies an already projected DeviceStatus.
The mailbox uses a nonblocking atomic flag to serialize the small
by-value copy, never holding it across rendering or a sink callback.
Readers receive a coherent copy or an unavailable result. The initial
capture TTL is one second, additional to each source's age at capture.
Equal timestamps cannot replace a snapshot; publisher clock rollback
permanently disables the instance. A failed invalidation under contention
must be retried by the owner; readers still enforce the capture TTL.
No pointers into live configuration or mutable cache are published.
This is RAM-only, not a boot identity or actual FreeRTOS worker.
The caller must ensure a valid monotonic clock and handle contention.

## Offline response framing
A caller-owned 4096-byte body workspace and 768-byte header workspace
prepare a complete response before any send. Successful routes require
a fresh coherent snapshot. Admission failures, unavailable snapshots
and render failures produce empty error bodies. The output is reset
before preparation, avoiding residual data from earlier responses.
Headers use exact Content-Length, Connection: close, no-store,
nosniff, DENY, no-referrer and restrictive CSP (inline style is needed
by the static dashboard). No external content, cookie, redirect or
transfer encoding is produced. Unsupported methods include Allow: GET.
An unauthenticated 401 route plan maps to 403 at this temporary framing
boundary because no authentication scheme/challenge is selected.
The future listener must define actual authentication, request parsing,
TLS, peer admission, per-connection ownership, write deadlines and
gate revalidation before sending. This code does not implement these.
The capture TTL is checked at preparation, not during eventual send.
No socket or network listener is opened by fixtures.

## Connection authorization lifecycle
The initial qualification candidate is mutually authenticated TLS with
an independently verified client certificate mapped to an explicitly
authorized reader principal. This avoids introducing a password
database or bearer session before credential provisioning is designed.
It is not a final product authentication decision. The TLS adapter
must verify the certificate chain, identity, validity, intended usage,
revocation policy and role; local peer checks must use actual socket
and interface information, not client-supplied metadata.

ReadSession accepts trusted adapter evidence once, binds nonzero
connection and principal identities and authorization policy revision,
and allows one request claim during a provisional five-second
monotonic lifetime. A second claim, changed binding, lost admission,
expiry or clock rollback permanently closes the instance. Revalidation
is required before each response write. The caller owns a single
connection and serializes access to the session. No TLS verification,
cryptographic credential, principal registry, random session ID,
listener or actual network activity is implemented. A session cannot
be treated as proof that the external evidence was honestly obtained.

## Single response exchange contract
The synchronous adapter template claims a previously qualified
ReadSession once, prepares a response from the snapshot mailbox and
passes header/body segments of at most 512 bytes to the driver.
It checks current connection evidence and monotonic time before
and after each write and denies short writes rather than retrying
an uncertain transfer. Successful responses have an additional
provisional 250ms cooperative budget from preparation start.
The mailbox's one-second age bound applies at acquisition; the
additional budget can extend age at the end of transfer. Error
responses still obey session lifetime. Every outcome retires the
session and resets the caller workspace. On failure, the driver
must close the underlying connection and discard incomplete response
framing. Bytes already accepted cannot be recalled, and a blocking
driver cannot be preempted by these checks. No actual driver, TLS
validation, request parsing, real deadline or socket cleanup is
qualified. The reset is ordinary buffer clearing, not secure erasure.

## Bounded request profile
The offline parser consumes one complete ASCII HTTP/1.1 frame (at most
4096 bytes), exactly GET / or GET /api/v1/status. It requires one Host
matching trusted configured authority exactly; the preliminary authority
character profile is DNS/IPv4-style, not a general authority parser.
At most 32 unique case-insensitive field names and 1024-byte lines are
accepted. No folding, controls, transfer encoding, nonzero content
length, trailing data, pipelining, upgrade, forwarding metadata,
cookies or authorization fields are supported. Unknown inert headers
are ignored, not passed to authentication. Rejection yields no target;
the future listener must close without forwarding a malformed frame.
This is a strict subset, not a general HTTP server or incremental
network parser. The listener must qualify bounded read accumulation,
deadlines, exact configured authority, admission and closure; it must
not treat an isolated valid prefix as proof that later bytes are absent.

## Host mTLS qualification fixture
The MemoryBIO test performs real OpenSSL-backed handshakes in memory
with disposable synthetic CA and leaf certificates, explicit server
and client extended key usages and required client verification.
Seven fixtures cover a verified reader, same-name trusted but unlisted
client, absent client certificate, untrusted client, wrong client
usage, wrong server hostname and untrusted server. An exact DER leaf
fingerprint distinguishes the authorized test principal from another
certificate with the same name. The application-level reader mapping
is a fixture assertion, not production authorization code. The
temporary private directory and generated certificates are removed by
the test; no sockets or actual credentials are used. This does not
qualify ESP-IDF mbedTLS, trusted time, revocation, certificate rotation,
provisioning, session resumption, local peer identification or listener
resource/deadline behavior. Those remain prerequisites.

## One-shot request accumulation
RequestFrame collects at most 4096 bytes in caller-owned RAM and
recognizes CRLF CRLF across fragment boundaries. It rejects excess
bytes in supplied fragments, capacity exhaustion without a delimiter,
and malformed complete frames via the strict parser. Consumption is
single-use and clears the buffer. No raw header or arbitrary text
is returned. Recognition of a complete header block does not prove
the peer will send no more bytes; the future connection owner must
never process another request on this connection. No network I/O,
deadline or TLS admission is supplied by this accumulator.

## Single-request connection contract
The synchronous mock adapter joins RequestFrame and ReadSession with
the existing response exchange. It accepts a fresh ready session and
exclusive caller-owned request/response workspaces. Each read is
bounded to 512 bytes and checked before and after against current
authorization and a provisional one-second request budget. Zero,
oversized, truncated or malformed input fails closed. A parsed target
is passed to the fixed GET exchange, never raw header data. All
normal returns retire the session, reset buffers and invoke the
driver close callback once; close failure is reported as failure.
A later second request is not read or processed. Excess bytes already
in the same fragment are rejected; a later fragment is not evidence
that the first header was the entire peer stream. The close callback
must actually close the connection. The adapter must not throw or
block indefinitely; cooperative checks cannot interrupt a driver.
This is host/mock integration only, not an ESP-IDF TLS listener.

## Target compile/link diagnostic
ESP-IDF v5.5.6 supports server/client roles and retaining peer
certificates. Keep existing global TLS configuration; do not reduce
the record buffer or certificate retention simply to save heap.
See https://docs.espressif.com/projects/esp-idf/en/v5.5.6/esp32s3/api-reference/protocols/mbedtls.html
and https://github.com/espressif/esp-idf/blob/v5.5.6/components/mbedtls/Kconfig.
The vendor HTTPS client example's memory estimates do not qualify
a mutually authenticated server.

POWERWATCH_LOCAL_MANAGEMENT_QA defaults off and is enabled only
in the existing nonpublished opt-in CI build. It links a synthetic
one-shot in-memory exchange, a server config defaults/required-auth
API probe and a static workspace capped at 10240 bytes. It checks
server support and peer certificate retention at compile time.
The opt-in ELF is inspected for actual parser, response and TLS
configuration symbols; the default ELF must not contain the QA
entry point. Build size is reported. If physically run, the probe
logs type sizes and performs only a local synthetic exchange and
configuration initialization/free, without handshake or socket.
These checks establish neither actual mTLS evidence nor peak heap,
stack, fragmentation, deadlines or coexistence under network load.
No keys, credentials or firmware flashing in this increment.

The shared ManagementWorkspace defines the single static aggregate
used by the QA probe and host size regression. On the observed
x86_64 ABI, the aggregate is 9104 bytes (request 4112, response
4888, snapshot 104); the separate session is 56 bytes. These are
sizeof measurements, not peak heap or target ABI values. Per-type
host assertions and the shared 10240-byte aggregate limit prevent
unreviewed growth. The request accumulator is single-use; this
aggregate is not a reusable production connection pool. Future
integration must separate the persistent snapshot owner from
per-connection lifetimes. TLS allocations, task stack, driver and
allocator overhead are excluded.

## Sequential connection ownership
The original QA aggregate was single-use. ConnectionSlot now
separates the persistent snapshot from the in-place optional
request/response storage. A nonblocking exclusive lease must be
reserved before accepting a connection. Each lease admits at most
one serve call. A successfully confirmed transport close allows the
next lease to construct fresh buffers without heap allocation; a
failed close, abandoned lease or uncertain cleanup locks the slot
until restart. Early accept/handshake failures may retire a lease
only with confirmed cleanup. The caller must not treat the Boolean
as evidence independent of the actual transport driver. Contention
does not accept or operate on a connection. No real listener or TLS
driver is implemented. The overall static workspace limit remains
10240 bytes. Host tests cover sequential requests, denied concurrent
leases, failed request with confirmed close, close failure and
abandoned reservation.

## Target reader evidence boundary
The mbedTLS adapter requires independently qualified connection identity,
local admission, trusted time, a full non-resumed handshake and a
required-verification TLS configuration. It checks the SDK verification
result, obtains the retained peer leaf, limits DER length to 8192 bytes
and hashes it before any further SSL API call. It returns reader evidence
only on an exact match to a locally provisioned leaf SHA256 pin and
nonzero principal/policy revision. The leaf pointer is never retained.
See https://mbed-tls.readthedocs.io/projects/api/en/v3.6.6/api/file/ssl_8h/
for the peer certificate pointer lifetime requirement.

The 8192-byte bound limits hashing work, not allocations already made
by certificate parsing. No trust store, pin provisioning, TLS setup,
resumption prevention, revocation or trusted-time source is implemented
by this helper. The owner must qualify those independently and must not
reuse evidence across changes to TLS identity or policy. The mock SDK
fixture tests the extraction/authorization boundary with real SHA256;
synthetic bytes are not X.509 certificates. The opt-in target probe
links the adapter but calls only its denied path. Actual target TLS
handshake and runtime resource validation remain open.

## Qualified time admission
The existing ClockPolicy/SNTP service only checks plausibility.
QualifiedTime instead accepts a boot-local observation from a
separately qualified time owner, with an exact nonzero source and
policy revision, verified evidence, increasing sequence, and a UTC
estimate associated with the same local monotonic instant. The
initial limits are 1000ms claimed uncertainty, two seconds of
wall-clock deviation and a five-minute observation lifetime.
Every use checks current source authorization, scope, wall-clock
range and drift. Invalid or expired evidence hides the lease;
monotonic rollback permanently locks the instance. Recovery needs
new evidence with a strictly newer sequence, except after rollback.
The replay guard is RAM-only and does not survive reboot. Authority
revocation and revision changes are external owner responsibilities.

This does not establish a trusted time source, verify a signature,
set system time or establish certificate validity margins. Actual
TLS verification must also qualify the clock during the handshake;
a post-handshake check alone is insufficient. Clock uncertainty,
network time provisioning and cross-boot trust remain open.

The reader extraction API now requires a QualifiedTime owner and a
current TimeCheck instead of a standalone trusted_time flag. Invalid
or expired evidence denies extraction before any SDK peer certificate
call. This is a post-handshake admission check, not a replacement for
TLS verification against a qualified clock during the handshake. The
actual TLS owner must supply the real local time read and independently
qualified source authorization, revalidate before and during handshake
and after it, and fail closed on loss of trust. No caller that supplies
only unauthenticated SNTP plausibility can satisfy this contract.

## Native pinned mbedTLS qualification
The separate CI job builds native static libraries from the exact
ESP-IDF v5.5.6 mbedTLS submodule commit
2b96dd8eebe880f304c69976b3c2fa0c5100cbb6 (3.6.7). It requires
the actual submodule checkout and rejects a different or modified
tracked tree. It uses the library's native default configuration,
not the ESP32 hardware-accelerated port configuration. Two bounded
in-memory pipes carry TLS 1.2 handshakes; fresh contexts, no session
cache, no sockets or listener. Temporary synthetic certificates
exercise required peer verification, same-name unlisted leaf,
missing certificate, untrusted client/server, incorrect client EKU
and hostname mismatch. Successful exchanges use the production
reader extraction API, an independent leaf hash and a synthetic
QualifiedTime observation; expiry denies reader extraction.
The private temporary directory is removed on completion, including
failed tests. No generated keys or native artifacts are published.
The new CI job must pass before claiming native qualification.
ESP32 handshake execution, allocator behavior, real trust provisioning,
revocation and authenticated time remain unqualified.

## Offline diagnostic CSV
The schema 1 serializer emits a fixed ASCII header and one row
with CRLF delimiters, bounded by a 768-byte caller buffer.
The columns are schema, uptime milliseconds, network readiness,
supply, three voltages in V, Telegram and Healthchecks states,
four memory byte counts and the separate forecast mode/slot/end UTC.
Unavailable numeric fields are empty, distinct from measured zero.
No arbitrary strings, formulas, addresses or credentials are emitted.
Shared JSON/CSV enum and resource validation keeps the formats
consistent; invalid forecast slots or epoch bounds suppress the end.
A failed serialization returns zero and an empty C string.
This is a single already-projected snapshot, not historical logging,
a file writer, a MicroSD reader or an HTTP route. Future exports must
qualify snapshot freshness and actual authorization separately.

## Resource diagnostics
The projection and all three renderers share a 60-second inclusive
resource capture-age bound at the diagnostic snapshot's uptime;
future timestamps and inconsistent counters are unavailable.
The HTML page additionally reports sample age in milliseconds and
the largest free internal block divided by total free internal RAM,
in tenths of a percent. The ratio is unknown when total free is zero.
It is a descriptive contiguous-block share, not an exact fragmentation
percentage, allocation guarantee or TLS admission threshold. JSON
and CSV schema 1 remain unchanged. Actual live resource collection,
peak TLS allocations and target runtime measurements remain open.

## Non-secret configuration inventory
ConfigurationView reports five fixed services (Wi-Fi, Shelly,
Telegram, Healthchecks and energy schedule). Each observation has
separate administrative intent and profile state; a configured
profile does not mean an enabled or running service. Missing and
invalid are only accepted when the owner has independently
distinguished those outcomes. Unavailable, future or older than
60-second observations become unknown. Invalid enum values map
to unknown. The standalone schema 1 JSON serializer accepts only
fixed states and keys with a 768-byte buffer. It contains no
credential, endpoint, account identifier or raw profile contents.
This is an offline view, not a configuration loader, mutation
API, authorization result, persistence mechanism or service startup.
The owner integration and actual configuration changes remain open.
