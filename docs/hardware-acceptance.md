# GEEK first hardware acceptance

Status: pending physical owner acceptance. Use only a positively identified GEEK, not another attached USB serial device.

## Before flash
1. Record physical model and revision, current firmware version if available.
2. Confirm USB serial identity by unplug/replug on the intended computer.
3. Save the current 16 MiB flash image privately, verify checksum, and confirm recovery procedure. Do not commit backups or NVS contents: they may contain Wi-Fi/API secrets.
4. Download the exact successful GitHub Actions QA artifact. From the repository, run `python3 tools/verify_qa_firmware.py /path/to/extracted-artifact --commit <full-40-character-sha>`. This validates hashes and flash layout, not cryptographic signing. Confirm the commit against the trusted GitHub run.
5. Do not enable flash encryption, secure boot, eFuse changes, or erase-all in development.

## Foundation boot acceptance
- Confirm boot without reset loop or watchdog faults.
- Confirm IDF version, flash size and PSRAM heap diagnostics; PSRAM heap is not necessarily the physical total.
- Confirm state is unknown at boot and all external integrations are disabled.
- Record serial output without secrets, free internal heap and reset reason.
- LCD/SD/Wi-Fi acceptance is a separate stage; a successful serial boot does not qualify them.

## Next hardware increment
LCD diagnostic: five horizontal bands red/green/blue/white/black with a yellow one-pixel border; photograph all edges and colors. BOOT short press toggles backlight on release; long press (at least 1 s) selects monitor/diagnostic mode on release. Holding during boot enters ROM download mode, not the app. Default cardless acceptance: boot without a MicroSD card, with both history and SD diagnostics disabled; verify LCD and the independently admitted live monitoring/notification paths. Optional SD diagnostic acceptance is separate: enable POWERWATCH_SD_PROBE explicitly, test no card then a spare card, reboot between tests. The diagnostic does not mount, format or write sectors. NVS initialization may write internal metadata, but no erase or settings write is requested. Check fresh/unconfigured and error diagnostics. Wi-Fi onboarding is a later stage.
No live Telegram/SvitloBot/Healthchecks integration until mock tests and the specific endpoint configuration are accepted.


## Offline monitor hardware acceptance

Use verified successful build 456da8a or a later independently checked build.
Preserve the original private flash backup. Use an unconfigured board.

| ID | Action | Expected |
|---|---|---|
| LCD-M01 | Boot normally | Diagnostic color bands and full yellow border |
| LCD-M02 | Short press and release | Backlight off once |
| LCD-M03 | Short press again | Diagnostic image visible |
| LCD-M04 | Hold BOOT for 2 s, release | Monitor displayed, integrations disabled |
| LCD-M05 | Check three phases | --.- В and НЕВІДОМО, not zero or outage |
| LCD-M06 | Inspect Ukrainian labels | Legible, no clipping or mirrored glyphs |
| LCD-M07 | Observe unchanged screen for 60 s | No visible flicker or unexpected reset |
| LCD-M08 | Backlight off, long press, backlight on | Correct selected screen |
| LCD-M09 | Long press while visible | Toggle diagnostic/monitor screen |
| LCD-M10 | Switch screen 20 times | No DMA timeout or watchdog |

Record commit, checksum, board revision, each result, photographs and sanitized
serial diagnostics. These tests do not qualify live voltage, TLS or Wi-Fi.
Do not force another DMA transfer after a timeout.

## Resource diagnostics
Builds including the resource diagnostic increment emit pw_resources at entry
to the main loop and every 60 s. Record internal free/minimum/largest block,
PSRAM free/largest block and main-task stack high-water mark (ESP-IDF bytes).
Capture a baseline, after 20 screen switches, and after an idle 10-minute run.
Debug logging can report monitor render time in microseconds; it is not
enabled by default. Do not enable verbose HTTP/SDK logs with live secrets.
No acceptance threshold is declared until actual hardware data is collected.
These are main-task/heap observations, not separate worker stack measurements.

## Local hybrid and external power-check acceptance (pending)
Use a separately qualified opt-in build and a dedicated test check, never
the production check. Verify the board, backups, private configuration
and backup-powered reference before enabling the local mode.
Do not manipulate live mains wiring for this test. Use an approved
isolated fixture or an existing safe disconnect method.

| ID | Scenario | Expected |
|---|---|---|
| HYB-01 | Missing/corrupt profile or mismatched meter IP | No admitted startup |
| HYB-02 | Both targets unreachable before STA readiness | Wait, no local probes |
| HYB-03 | Valid profile and ready same-subnet targets | One worker of each kind |
| HYB-04 | Fresh stable all-phase voltage | Present, measured values |
| HYB-05 | Shelly unavailable, independent reference responds | Suspected outage after confirmation; unknown volts |
| HYB-06 | Reference and Shelly unavailable | Unknown, never measured zero |
| HYB-07 | Shelly returns ICMP reply before valid RPC | No measured recovery until confirmed RPC |
| HYB-08 | Wi-Fi interruption and reconnection | Stale data rejected, no duplicate workers |
| HYB-09 | Exercise LCD and backlight during polling | Responsive UI; record heap/stack and render latency |
| HC-01 | External time or transport qualification absent | No HTTPS worker startup |
| HC-02 | Qualified dedicated test check, stable outage | Fail signal, only after policy admission |
| HC-03 | Confirmed measured recovery | Success signal, respecting cadence |
| HC-04 | Network/time loss with queued or active request | No new request, cancellation/drain; remote receipt may already have occurred |
| HC-05 | Test TLS peer with wrong hostname or untrusted CA | No accepted response or credential exposure |
| HC-06 | Test server 429, malformed body, stalled response | Respect retry policy; bounded ownership; record actual deadline |
| HC-07 | Repeated changes, at least 30 minutes | No concurrent transport, no watchdog, measure heap and stack |

HC tests are not yet runnable end-to-end: independently trusted time,
qualified target TLS and explicit external caller remain open.
Record actual timestamps, evidence source (measured/inferred), artifact
SHA and sanitized logs. Never include the check UUID or credentials.

### Dedicated cardless local target configuration
The cardless-local-compile CI job enables only POWERWATCH_LOCAL_HYBRID
and requires both history modes, SD and optional diagnostics disabled in
the effective SDK configuration. It verifies linked local monitor entry
points, absence of the specified history/SD symbols and unsigned image
layout. The original job was compile-only; the updated job retains a
separate profile-bound QA artifact without activating external services
or proving physical operation. The existing
all-options diagnostic build is not a cardless acceptance substitute.
First exact-head result: 9bd36a5ba9bae4446899e877969c007a1609b563,
CI run 48353472603, cardless-local-compile job 148480119078: PASS
(all six jobs passed). The linked local startup functions were present;
the specified history and SD paths were absent. CI recorded:
- Cardless local app SHA256: 66d92ff7c55ca07a86f5aef157d894881f6b72dc7d6135ec46b471ee5d4bef38
- Effective sdkconfig SHA256: b118597d6d9245ddc20fef76c8ce584d8f8d7b4ddb177f657adab97299149aee

These are CI log observations, not an independently recovered cardless
image. Only the separate default Foundation artifact 16307529372 was
independently downloaded and verified (six manifest files, layout and
source identity). Do not substitute it for a provisioned cardless local
build. Both profiles remain unsigned and physical acceptance is NOT RUN.

For the updated CI job use the distinct geek-qa-cardless-local-<commit>
artifact and verify it offline:

    python3 tools/verify_qa_firmware.py /path/to/extracted-artifact --commit <full-sha> --profile cardless-local

The eight manifest entries include the effective sdkconfig and a fixed
BUILD_PROFILE label. The verifier checks required and forbidden options,
target, hashes and flash layout. This is profile evidence bound by an
unsigned manifest, not cryptographic attestation of the binary or proof
of runtime behavior. Compare the downloaded bundle with the trusted CI
run. First retained artifact: af5492c, CI 48355186743, six jobs PASS; both profiles independently verified. See docs/evidence/cardless-artifact-qa-20261209.md for exact identifiers and hashes.

For hardware review, obtain the SHA256 of SHA256SUMS from the trusted
exact-profile CI job log (not from the downloaded archive) and additionally
pass --expected-manifest-sha256 <64-lowercase-hex-digits>. A mismatch
fails even if the bundle has been modified and its internal manifest
recomputed. Use the same option for Foundation. A match is an independent
digest comparison, not a signature or authorization to flash.

### Cardless measurement continuity: clock fault
A regressing monotonic clock during measurement begin/finish now locks
the measurement owner, clears its observation, publishes loss of
continuity at the last accepted monotonic instant when a stable state
existed, and prohibits further acquisitions. A snapshot requested
before the last accepted instant is marked locked/unknown even before
the synchronous owner sees the fault. An observation later than its
publication is not fresh evidence. Host regression covers active and
idle rollback; hardware execution and recovery by reboot remain
unqualified. No history, SD, clock synchronization or external service
is needed for this policy.

### Shared measurement envelope
The pre-existing 0..400 V development measurement envelope is now
enforced by the common classifier as well as the RPC decoder and
display formatter; Telegram uses the same classifier. An invalid
phase cannot establish a stable mains baseline or recovery transition,
and invalid evidence after a stable state breaks continuity. The
400 V limit is not a protection or disconnect threshold. No changes
to the meter or power-control functionality are introduced.

### Integrated cardless local policy fixture
The host fixture links the production measurement owner, paired ping,
hybrid health, LCD model and Telegram voltage/intent policies without
history, SD, sockets or NVS. It exercises three-sample confirmation,
phase loss, confirmed zero, confirmed restoration, subsequent edit,
Wi-Fi admission loss and re-established baseline. The latter requires
reconciliation rather than fabricating a measured restoration edge.
Independent ping inference yields an unhealthy dedicated power-check
signal, blank voltage values and no eligible Telegram voltage post.
Fresh invalid RPC data, expired ping evidence and loss of network
admission do not establish a measured outage. This is synthetic host
policy QA, not actual Shelly, Wi-Fi, LCD or Telegram runtime acceptance.

### Paired reachability clock fault
PairedPing now locks on a regressing monotonic clock at begin/finish,
clears both reachability classifications and prevents new acquisitions.
A snapshot before the last accepted instant is explicitly locked and
unknown even before the owner observes the regression. The integrated
cardless fixture verifies that such a fault suppresses inferred outage,
the LCD suspected-outage status and dedicated power-check dispatch.
This is host policy qualification, not a physical networking test.

### Cardless Shelly task fixture
The host fixture links the real Shelly worker, measurement policy and
credential-wipe implementation. A deterministic mock task scheduler,
monotonic clock, admission check and RPC result provider exercise
startup validation, one-shot reservation, cadence, Wi-Fi admission
loss and re-admission, RPC failure, recovered baseline and terminal
cleanup fault. The published snapshot is checked through the actual
reader, and the copied synthetic credential is checked after task
exit. A separate process covers failed task creation. This does not
exercise real scheduling, concurrency, sockets, hardware or physical
power loss. No history or MicroSD is required.

### Cardless Telegram task fixture
The existing synthetic NVS and HTTP fixture also links the actual
Telegram worker. Four independent boot processes check delayed
qualification (clock, network and exact meter binding), shared HTTPS
lease contention, ordered preflight, acknowledged delivery, stop,
profile-read failure, task creation failure and cleanup lock with
the pending record retained. The real firmware runtime, profile
decoder, NVS adapter and SDK POST wrapper participate. The scheduler,
network admission, NVS contents and HTTP responses are synthetic;
no real credentials, network traffic, flash or history storage is
used. This is not physical or concurrent RTOS acceptance.

### Cardless external power-check adapter fixture
The real external power-check adapter, hybrid supervisor, dispatch
controller and mailbox are linked to deterministic clock, readiness,
measurement and transport mocks. Test confirmed independent-reference
inference, present-power recovery, cancellation on qualification
loss, suppression of both-unreachable/stale/mismatched/invalid
evidence, and permanent cleanup-fault lock. SvitloBot configuration
remains denied pending application response qualification. This is
not a live HTTPS, clock-trust, physical meter or RTOS concurrency test.

### Cardless Healthchecks worker integration
This host fixture links the real external power-check adapter and
the real HTTPS transport worker, including the shared outbound lease,
mailbox and dispatch controller. Mock task notifications, time,
measurements and HTTPS replies verify that a queued outage request
is cancelled before exchange on qualification loss, recovery uses
the success endpoint, invalid readings suppress a lagging ping,
and cleanup failure locks further work. An independent boot fixture
checks that a 200 response without the exact application acknowledgement
does not permit further requests. No real endpoints are contacted.
Physical network, scheduler concurrency and service response
qualification remain separate acceptance gates.

### Bounded resource probe
The periodic resource log now includes capture_us, the elapsed time
between two monotonic reads around the independent heap and stack
queries. Negative/regressing time, spans above 10 ms, impossible
counter relationships or integer overflow produce an unavailable
sample rather than quantitative output. This conservative development
limit requires hardware measurement; counters are not atomic and
ordinary concurrent allocations can cause an unavailable sample.
The fixture links the actual probe with SDK counter/time mocks.
No heap allocation guarantee, worker stack measurement or physical
resource acceptance is inferred from this test.

### Offline resource evidence review
For an already sanitized, plain-text serial log from the resource-probe
build, use `python3 tools/review_resource_log.py capture.log`. The tool
reports observed minima, distinct valid resource timestamps, capture duration, unavailable or malformed
samples and timestamp regressions; it never echoes raw lines or connects
to the device. It accepts at most 4 MiB. Capture each boot separately.
A successful summary does not qualify physical memory, task stack
thresholds, worker-specific stacks, or any other hardware acceptance.

### Worker stack diagnostics
Shelly, Telegram and HTTPS workers emit task-local high-water marks
at most once per 60 seconds of monotonic progress after work (clock
regression restarts diagnostic cadence). HTTPS does not wake solely for
diagnostics. Values above the configured stack size are unavailable;
zero is retained as an observation requiring investigation. The SDK
reports the stack watermark, not a guarantee of safety. No task handle
is inspected across deletion or from another task. Physical stack
measurements, workload coverage and acceptance thresholds remain open.

The offline resource reviewer also summarizes pw_stack lines from
the Worker Stack Diagnostics build. Separate fixed task streams
retain observed minimum free bytes, zero samples, unavailable samples
and malformed counts. The expected stack sizes are 8192/12288/8192
bytes for Shelly/Telegram/HTTPS. Timestamp ordering is checked within
each stream, not between independently scheduled tasks. A worker
without observations has a null minimum, never a fabricated zero.
Zero watermark, malformed data or regression make the CLI exit
nonzero. Missing tasks alone do not prove failure or acceptance:
the default build does not enable all integrations. No raw log line
or unknown task name is echoed. Hardware acceptance remains false.

### Required worker coverage before review
Foundation builds may intentionally have no integration workers.
For a separately admitted local monitoring workload, select the
workers actually expected to run, for example:

    python3 tools/review_resource_log.py capture.log --require-worker shelly --minimum-worker-samples 3

For an admitted Telegram or HTTPS workload select those workers
explicitly as well. Repeated copies of one timestamp do not count
as independent observations; unavailable or malformed samples do
not contribute to coverage. The default minimum of two distinct
timestamps is an evidence collection aid, not an acceptance threshold.
Keep one boot per sanitized log. Record the exact build, test scenario,
physical measurements and actual task activity separately. The tool
does not assert physical acceptance or enable any integration.

The host MonitorControls regression also checks the 999/1000 ms
boundary under deterministic 40 ms edge debounce, twenty consecutive
cardless page transitions and suppression of duplicate releases.
A clock regression while a button is held must discard that gesture;
a subsequent fresh gesture still works. This exercises production
control policy, not electrical button timing, LCD transfer or flicker.
The physical LCD-M01–M10 and Foundation record remain NOT RUN.

The monitor raster host regression compares twelve logical display
frames (six statuses and two Wi-Fi states) rendered using all supported
stripe heights from one to eight rows. Each stripe must match the
eight-row reference frame pixel for pixel and leave unused buffer
space untouched. This checks software raster boundaries and partition
invariance, not LCD DMA timing, physical color accuracy or flicker.


For a longer resource observation, explicitly select an evidence count
with --minimum-resource-samples N (1–10000, default 1). Identical repeated
records and unavailable samples do not increase distinct valid coverage.
A count requirement does not establish elapsed duration, workload coverage,
a memory threshold or hardware acceptance. Record those separately.


Optional --minimum-resource-span-ms and --maximum-resource-gap-ms
requirements check the observed time span and largest interval between
distinct valid main-resource observations within one boot. Unavailable
records do not fill gaps. A gap requirement needs at least two valid
timestamps. These are opt-in evidence-quality requirements, not physical
stability, uptime attestation, worker coverage or memory thresholds.
Choose the limits for the actual test scenario.


For explicitly selected workers, --minimum-worker-span-ms and
--maximum-worker-gap-ms apply independently to each worker's valid
distinct timestamps. Missing or unavailable observations do not fill
a gap. A positive window constraint requires --require-worker.
These optional evidence requirements do not qualify physical stacks.


Optional --minimum-shared-span-ms N (N >= 1) requires an overlap
of the main-resource observation endpoints and all explicitly
required worker observation endpoints in one boot. Missing or
disjoint windows fail. This is an endpoint intersection, not proof
of continuous simultaneous work. Use the separate gap and count
requirements as well, and record the actual hardware workload.

A zero main-task stack watermark is retained as a valid numeric
observation, counted explicitly, and makes the offline reviewer exit
nonzero, like a zero worker watermark. This is an investigation gate,
not a diagnosis of overflow or a physical acceptance threshold.

### SDK network log qualification (pending physical evidence)
The selected ESP-IDF HTTP client, TCP transport and ESP-TLS components
use compile-time LOG_LOCAL_LEVEL=0; mbedTLS debug is disabled. Target CI
checks compile metadata for every selected component translation unit.
Exact 8c700ef CI 48359781850: all six jobs PASS; each of the four
firmware profiles checked 4 HTTP client, 5 TCP transport and 5 ESP-TLS
translation units. Foundation and Cardless Local bundles independently
passed all 14 manifest checks, profile and layout verification. This
is compile metadata and unsigned artifact evidence, not a device log test.
This suppresses the ordinary level-checked SDK macros, not all possible
output channels. PowerWatch numeric diagnostics remain enabled.
Use only synthetic canaries in a separately admitted TLS fixture.
Check success, malformed headers, DNS/TLS failures, cancellation,
timeout and cleanup captures for raw or encoded canaries. Keep captures
private; record only counts and sanitized evidence. Do not enable verbose
SDK logging, export crash dumps or use production credentials for this
test. For offline screening use:
    python3 tools/review_log_canaries.py capture.log --canaries-file private-canaries.txt
Provide only synthetic values (one unique 12–128 printable non-space
ASCII value per line, maximum 32); keep both inputs private. The tool
checks raw, selected percent/JSON escapes and base64 forms. Exit 1
means a match, 2 means invalid input; exit 0 means no matching
representation was observed, not proof of complete redaction.
It cannot identify fragmented, transformed, unknown or omitted
credentials, nor qualify an unexercised scenario.
Physical redaction and transport qualification remain open.

### Explicit resource floors for TLS qualification
For each separately reviewed workload, supply --minimum-memory FIELD BYTES
for selected main resource fields (internal_free, internal_min,
internal_largest, psram_free, psram_largest, main_stack_min), and
--minimum-worker-stack WORKER BYTES for each required worker whose stack
reserve has been reviewed. These flags are repeatable for distinct fields
or workers. A worker floor requires --require-worker for that worker.
Missing observations or minima below the specified floors fail the review.
The tool supplies no default byte thresholds; choose and record them
before the run, based on the exact firmware and workload. Keep duration,
sample coverage and maximum-gap gates enabled separately. Periodic heap
samples and stack watermarks are not a guarantee of peak allocation safety.

### Isolated TLS wire fixture readiness
Run python3 tests/tls_fixture_test.py on the host. The fixture listens
only on loopback with a disposable certificate, forces TLS 1.2 and
provides exact raw vectors for valid length/chunked framing, duplicate
length, mixed length/transfer encoding, short/long body, missing or
malformed length and unfinished chunking. Host tests verify the bytes,
not the ESP-IDF parser. Separate header/body stall vectors use bounded\nevent waits; the host client times out and a subsequent independent\nrequest succeeds. These are host timeout observations, not evidence of\nESP32 cooperative cancellation or a maximum SDK cleanup latency.\nThe fixture suppresses request-path logging and
does not reflect synthetic query values in these responses.

A separate hardware fixture needs an explicitly admitted isolated
network endpoint, exact DNS identity, a reviewed certificate trust
path and independently qualified device time. The current ESP-IDF
bundle does not trust the disposable host certificate. Do not disable
certificate or hostname verification or add a fixture CA to production.
No LAN listener, firmware trust change or external caller is enabled
by this host test. Device parser and timing qualification remain NOT RUN.

### Private TLS fixture certificate admission (offline only)
Use a distinct short-lived private fixture CA with CA:TRUE,pathlen:0 and
certificate-sign/CRL-sign usage. The leaf must have CA:FALSE, digital
signature, serverAuth and exactly DNS:powerwatch.invalid as its SAN.
Use independent reviewed DER SHA256 values for both public certificates:
    python3 tools/verify_tls_fixture_identity.py ca.pem leaf.pem --expected-ca-sha256 <sha> --expected-leaf-sha256 <sha>
The verifier uses OpenSSL 3 strict direct-chain and hostname verification,
host time, and no system trust sources. Do not supply private keys. It is
an offline prerequisite, not a device admission token or trust-store update.
The firmware still uses the existing public bundle; an explicitly
isolated QA-only trust path, device time and network admission are open.

The host MemoryBIO regression additionally checks a real TLS 1.2 handshake
with only the selected private root, then compares the exact peer leaf
digest before application writes. An alternate valid leaf under the
same root and DNS SAN is deliberately denied. The firmware does not
implement this fixture pinning path yet. No host result can authorize
device-side connections or replace independent time qualification.

A separate C++ FixtureTlsPin callback is available for offline QA. It
requires exact direct-chain root and leaf digests, preserves SDK
verification flags and admits only once after successful full handshake
a fresh QualifiedTime check and a repeated exact peer-leaf check. The exclusive future fixture owner
must install the private root, required verification and hostname before
setup, prohibit resumption, and recheck time/network throughout.
No device caller, socket transport, trust installation or automatic
startup is implemented by this callback. Physical acceptance is open.

FixtureTlsHandshake provides a single-use cooperative handshake driver
for an exclusively owned preconfigured context. It checks the supplied
live gate and QualifiedTime before and after each call, requires
admission via FixtureTlsPin, and denies at the 10 s observed boundary
or 128 pending calls. The caller must supply nonblocking BIO and fresh
time evidence. A blocking SDK call can exceed the observed budget;
this is not a preemptive deadline. No application I/O, socket ownership,
context setup or device startup is provided by this driver.

All four ordinary firmware profiles must exclude linked FixtureTlsPin
and FixtureTlsHandshake symbols. The all-options build separately checks
both definitions in the local management component archive, to distinguish
successful compilation from an omitted source file. CI symbol evidence
does not prove runtime isolation, and no dedicated fixture image is
produced or admitted by this gate.

FixtureTlsContext owns a fresh isolated mbedTLS client context, validates
the exact DER root before parsing, and configures required verification,
fixed powerwatch.invalid hostname and TLS 1.2. The caller supplies a
nonblocking BIO and independently qualified time. The owner exposes no
application I/O or SSL pointer and releases its resources on denial or
successful handshake; no network close-notify is attempted. Setup and
cleanup duration still require measurement. Pinned native mbedTLS Make build and 16 real memory handshake cases PASS; exact target CI pending.

FixtureTlsBio wraps the supplied callbacks with live/time checks before
and after each delegated operation, a 1024-byte per-call transfer cap
and terminal closure on revocation, EOF or invalid callback result.
It preserves WANT_READ/WANT_WRITE. It cannot interrupt a blocked
underlying callback or undo bytes already transferred. The caller
must still own the nonblocking transport and close it independently.
No device socket or application I/O is enabled.

FixtureTlsSocket is a single-use loopback-only transport owner, with
nonblocking connect, zero-wait readiness polling, exact peer check,
live/time gates and terminal descriptor release. The 10 s observed
budget starts before opening the socket and includes BIO operations.
The host test uses only an ephemeral 127.0.0.1 listener. No DNS, LAN
endpoint, production credentials, or device startup are supported.
ESP-IDF compile/linked isolation and physical timing remain open.

FixtureTlsLoopback composes the context and socket owners without exposing
a transport handle or application I/O. Native QA uses an ephemeral
loopback Python SSL server, exact private CA/leaf pins, TLS 1.2 and three
scenarios (valid, alternate same-CA leaf and cancellation). Both owners
close on terminal state. No server application data is expected.
The socket deadline begins after context setup; SDK setup/cleanup and
physical deadlines still need qualification. No LAN or device activation.

The composed owner now enforces a shared observed 10 s budget before
setup through terminal cleanup, in addition to the lower-level limits.
Its numeric timing report includes setup, TCP connect, handshake
(including TLS context release), outer cleanup and total milliseconds.
A monotonic regression invalidates timing evidence; cancellation is
sticky. An admitted result requires valid in-budget observations through
cleanup and final authorization. No preemption of a blocked SDK call,
physical timing or memory qualification is claimed.

For the native five-case loopback regression, review the four valid
numeric timing lines with:
    python3 tools/review_tls_timing.py capture.log --expected-samples 4 --expected-budget-exceeded 1
The rollback case deliberately emits no valid timing line. The reviewer
checks counts and phase sums only; it does not bind individual outcomes
to sessions or prove hardware coverage. A future hardware record needs
explicit scenario identity and independent memory/log evidence. Keep
the resource-floor and synthetic canary reviewers separate.

The composed TLS owner accepts an optional resource probe callback and
retains five fixed observations: before setup, after setup, before
handshake, after TLS release and after outer cleanup. A skipped phase is
unattempted; an invalid or unavailable reading is not a zero measurement.
The shared read_resources() SDK helper is now in local_management/include.
The legacy main_stack_min field refers to the calling task watermark.
The callback can use that helper on an admitted device fixture; native
tests use synthetic counters only. Observations are not a memory admission
gate, exact peak allocation measurement, or physical acceptance result.
The caller must not reenter the owner from a callback.

Native loopback evidence now also contains one structured session record
per expected scenario. Run python3 tools/review_tls_sessions.py capture.log
to require the exact five cases, outcomes, budget status, timing sums,
and resource coverage. Bits 0–4 correspond to the five observation
slots in order. The native reviewer explicitly requires source=synthetic
and does not accept device records. Missing, duplicate or contradictory
records fail. The native CI runs both this and the aggregate timing
reviewer; neither proves physical memory or timing acceptance.

### Dedicated TLS fixture QA profile (compile-only)
CONFIG_POWERWATCH_TLS_FIXTURE_QA selects a separate app_main that logs
DISARMED and returns. The ordinary startup sources are excluded, not
merely bypassed at runtime; all other PowerWatch options must be off.
A retained compile anchor uses empty pins, no authority, no live/time
callbacks, no certificate and port zero, so it is permanently denied
even if called. Startup never calls the anchor. CI checks the selected
profile, required TLS symbols and exclusion of normal startup paths.
No binary is published for this profile and no physical flash, network,
NVS or test invocation is authorized. The updated Cardless Local
verifier requires the additional TLS option explicitly disabled; use
the exact older verifier revision for older retained artifacts.
The native test wraps SSL initialization, socket and connect: startup\ncreates no TLS context, and two explicit anchor calls create no socket.\n
The dedicated build metadata reviewer checks sdkconfig, compile_commands.json
and the linked symbol list independently. Only main/tls_fixture_qa.cpp may
be compiled from the main component. Missing or mixed options, duplicate
startup units or symbols, and ordinary integration symbols fail the gate.
This does not establish device startup behavior or authorize flashing.

### Boot-local fixture admission policy (offline)
FixtureTlsAdmission checks an immutable expected approval against a
proposed approval: plan SHA256, exact Git commit bytes, board identity,
boot nonce, CA and leaf SHA256, loopback port, and monotonic window.
The first attempt is consumed on success or denial. Revocation, a
changed identity, missing external verification, loss of isolation,
invalid time or expiry deny further use. The maximum window is 60 s;
the separate observed TLS lifecycle budget remains 10 s.
This is a policy over supplied evidence, not authentication: a future
exclusive owner must verify approval, board/boot identity and time,
bind the actual transport to the same plan, and prevent creation of a
second admission instance for that boot. No persistent replay protection,
device caller, network startup or actual owner authorization is provided.

The offline plan format is ASCII JSON with sorted keys, compact
separators and one terminal LF. Required keys are schema (integer 1),
scope (ONE_BOOT_LOOPBACK_TLS_HANDSHAKE_ONLY), commit (40 lowercase
hex), board and boot (32 lowercase hex each), root and leaf (64
lowercase hex each), port, not_before_ms and expires_ms. The plan
digest is external, not a self-referential field. Verify exact bytes:
    python3 tools/verify_tls_fixture_plan.py plan.json --expected-sha256 <reviewed_sha256>
Use only independently reviewed values, not a digest computed from an
untrusted plan at admission. The verifier does not check present time,
authenticate the owner, install trust, parse a plan on device or grant
network permission. The future exclusive owner must map these fields
and the externally reviewed digest to FixtureApproval. No actual plan
or hardware authorization is produced by the synthetic tests.

FixtureTlsAdmissionOwner consumes a caller-owned, single-task boot latch
before constructing any TLS context. It takes the port and certificate
pins solely from the immutable plan and checks the independently observed
running commit and admission evidence throughout the session. A second
owner sharing the same latch cannot start another session. Native tests
use synthetic identity/approval evidence; neither the owner nor the latch
is installed in app_main. The caller must retain exactly one latch for
the boot, independently verify evidence and prevent concurrent access.
This does not prevent recreation of a latch or replay after reboot.

Every exclusive-owner time callback now revalidates the full evidence
snapshot, including commit, boot, approval and isolation. A transient
mismatch cannot disappear on the next successful read. Raw monotonic
values are retained for cleanup telemetry, but time authorization is
removed when the admission is denied. The test injects a one-read
fault and verifies denial before the setup resource observation.

The C++ parse_fixture_tls_plan function consumes exact canonical bytes
(up to 4096) and a separately reviewed binary SHA256, rejecting any
alternate grammar, unknown field, overflow or invalid identity. It
clears the output on failure and converts all approved fields into
FixtureApproval on success. Synthetic differential tests compare every
field with the Python verifier. The function is not an authentication
mechanism and is not invoked by the dedicated QA startup.

Native loopback tests now consume canonical plan files generated by
Python and a separately supplied SHA256, rather than constructing the
approval directly. The real ephemeral port and DER certificate pins
are bound to each plan; running identity is supplied by a separate
synthetic callback. A changed plan is denied before owner creation,
and a loopback listener confirms no TCP connection. This is a native
test pipeline, not an authenticated hardware approval or device plan
delivery mechanism. The disarmed app_main remains unchanged.

### Offline TLS approval signature profile
The signature covers ASCII domain PowerWatch TLS fixture approval P256 v1
followed by one NUL byte and the exact canonical plan bytes. Use P-256
ECDSA SHA256, strict DER signature and exact 91-byte uncompressed P-256
SPKI DER, with an independently trusted SHA256 of that public key.
The C++ verifier additionally requires the reviewed plan SHA256 and
canonical grammar. It clears output on failure. Existing OTA P-256 v2
uses the shared primitive but its own unchanged domain and size limit;
TLS and OTA signatures are not interchangeable. Native fixtures use only
ephemeral keys. No real owner key, device identity, time, persistent
replay state or network authorization is established by verification.

The native loopback driver signs each canonical plan with a disposable
P-256 approval key separate from the fixture CA and server keys. It
passes reviewed plan and public-key SHA256 values separately to the
client. The client sets synthetic approval evidence only after the
signature and canonical plan are verified. Modified plan, modified
signature and wrong trusted key pin are each tested against a private
loopback listener and must open no connection. The five successful or
expected-denial TLS lifecycle scenarios remain covered. This does not
establish a hardware trust anchor, secure key provisioning, or replay
protection across boots. No device startup changes are made.

FixtureTlsTrust checks an externally anchored expected board, owner
public-key SHA256 and nonzero binding generation against the observed
record and independently verified device identity. It also requires
the authenticated plan board to match. Missing storage/identity
evidence, any mismatch or failed signature revokes the policy object.
There is no fallback to OTA keys, TLS CA keys, an untrusted record,
automatic initialization, rotation or recovery. The verification flags
are supplied evidence, not cryptographic proof of storage integrity.
Real trust-anchor installation, anti-rollback protection and the
actual ESP32 identity source remain unimplemented.

FixtureBootEpoch proposes the next persistent sequence from an externally
reviewed watermark and an independently verified exclusive read. A boot
ID is released only after exact verified durable receipt of the proposed
record. The provisional 16-byte ID is a big-endian 64-bit sequence and
eight bytes of qualified fresh entropy. Sequence zero with zero entropy
is a pre-provisioned initial record, never an implicit missing-record
default. A wrong or uncertain receipt locks the object; no retry or
automatic creation is available. The policy cannot establish actual
durability, entropy quality or an anti-rollback floor. A future owner
must supply those independently, retain exactly one epoch and latch per
boot, and bind the resulting ID to the signed plan. No NVS access,
hardware provisioning or physical test is implemented by this stage.

### TLS fixture boot record v1 (offline codec)
The 84-byte PWTB record uses offsets 0 magic (4), 4 version (1),
5 reserved zero (3), 8 board (16), 24 owner key SHA256 (32),
56 trust generation (8), 64 boot sequence (8), 72 entropy (8),
80 CRC32/ISO-HDLC of bytes 0 through 79 (4). All integers are
little-endian; this does not change the big-endian Boot ID format.
Sequence zero requires zero entropy; nonzero sequence requires nonzero
entropy. Board, key pin and trust generation must be nonzero.
CRC detects accidental corruption only. Independently authenticated
trust and an anti-rollback floor are still necessary even for a
well-formed record. No NVS namespace is created by the codec.

FixtureBootTransaction drives the codec and epoch through an abstract
exclusive store. It requires a current verified read, exactly one
write and commit, and byte-exact readback. Failure before write denies;
failure at or after the first write is uncertain and requires manual
reconciliation. No retries, initialization, erase or boot ID on failure.
Live trust/storage/exclusivity checks surround backend operations.
The backend must guarantee exclusive access and define commit semantics;
callbacks must not reenter. Fake-store tests do not prove NVS durability,
physical anti-rollback or safe power interruption. No SDK storage
adapter or device caller is installed by this stage.

FixtureBootNvs implements the abstract boot store in the isolated
pw_tls_qa namespace with key boot_v1. A valid existing readonly record
is required before any readwrite open. The adapter compares the exact
previous record and permits only a one-step sequence advance with the
same trust binding and changed entropy. It permits one set, one commit,
and a fresh readonly readback of exact bytes. No initialization, erase,
retry, implicit destructor commit or device startup wiring is present.
The process-local lock covers adapter instances only; an external
writer is not excluded by it. NVS commit/readback is SDK evidence,
not proof of power-loss durability or physical rollback protection.

The boot transaction now calls the backend's terminal abort operation
on every failure. The NVS adapter closes any staged handle immediately
without issuing a commit. Closing does not undo a possible persistent
write: any failure from the first write invocation onward remains
uncertain. SDK mock integration exercises 11 I/O faults and six
live-evidence revocation boundaries, exact receipt and stale floor.
The adapter lock is retained until destruction. Actual flash durability,
rollback resistance and power-loss behavior still require hardware QA.

The native signed-plan fixture now links the real boot transaction and
NVS adapter to an isolated SDK mock. Its reviewed initial sequence 1
advances to sequence 2; the confirmed boot ID supplies the live owner
identity. A correctly signed plan for sequence 1, an uncertain commit,
and failed readback must open no TCP connection. The simulated commit
error may still update the mock disk. Trust is checked independently of
plan content and on live observations. This is not real NVS persistence,
entropy qualification, secure provisioning or device startup evidence.

After an uncertain boot transaction, the offline reviewer can classify
an independently acquired observed PWTB record against the separately
reviewed old and proposed bytes:
    python3 tools/review_tls_boot_record.py previous.bin proposed.bin observed.bin --previous-sha256 <old_sha256> --proposed-sha256 <new_sha256>
The old and proposed records must be an exact one-step transition with
identical trust binding and changed entropy. Output is classification
only: exact_previous, exact_proposed, invalid_observation or
unexpected_record. Exit 0 means an exact match, 1 means invalid or
unexpected observed bytes, 2 means invalid input or reviewed transition.
Every result requires manual reconciliation. No record is written,
no retry or boot ID is authorized, and physical durability is not
established. The operator must acquire reviewed hashes independently,
not derive them from the potentially modified observed record.

### Factory board identity (QA-only adapter)
ESP-IDF v5.5.6 esp_chip_info and esp_efuse_mac_get_default supply
the chip model and six-byte factory MAC on ESP32-S3. The identifier
is the first 16 bytes of SHA256(ASCII PowerWatch TLS fixture ESP32-S3
board v1, one NUL, six raw MAC bytes). The adapter rejects other chip
models, SDK failure, zero, multicast or locally administered MACs.
No base/interface MAC fallback, logging, eFuse write, Wi-Fi startup
or automatic invocation is provided. This public-derived identifier
is not secret, proof of ownership, secure attestation or an
independent trusted identity source. The owner must verify it against
a separately established board identity. Host mocks are not a
measurement of any physical device.

### Conditional hardware RNG adapter (QA only)
Pinned ESP-IDF v5.5.6 esp_random.h and bootloader_random.h state that
esp_fill_random does not alone ensure true randomness with RF off.
The internal SAR ADC source requires exclusive access and must be
disabled before RF/ADC initialization. FixtureBootEntropy never
enables or disables the source, starts RF, or touches ADC registers.
It requires an externally established, verified, exclusive ADC source
lease in the isolated disarmed profile, with RF disabled. Checks
surround two eight-byte reads and the same nonzero lease must persist.
Constant blocks, repeated samples and reuse of the prior epoch entropy
are rejected, with no retry or released output on failure. These
sanity checks cannot measure entropy or establish cryptographic
randomness; a future owner must qualify and control the actual
source, ensure exclusive access and disable it afterwards.
No random values are logged. SDK mocks only; no device caller.

FixtureEntropySource adds a scoped enable/disable operation using
ESP-IDF v5.5.6 bootloader_random_enable/disable. The S3 implementation
touches SAR ADC, clocks and internal analog registers. Disable stops
the ADC timer, powers down SAR and holds digital reset, but explicitly
leaves the 8 MHz source running and does not restore every register.
The QA caller must reserve ADC/RF for the entire boot and must not
subsequently initialize them; this is not a general ADC lease manager.
An independent observer must establish inactive source before enable,
active source during sampling and inactive ADC source after disable.
The SDK functions return void; no physical verification is inferred
from their return. A scope guard invokes disable once on normal return
paths after enable, including sampling denial. Failed final evidence
returns cleanup_uncertain and releases no entropy. No claim is made
about cleanup after reset, hang or power loss. The process-local guard permanently consumes its activation before
the first SDK enable call; no later adapter instance can reactivate
it even after uncertain cleanup. Other SDK users are not controlled.
The caller must enforce independently qualified whole-boot isolation. No startup wiring.

FixtureBootIdentity composes the factory ID, exclusive entropy source
and persistent transaction. It checks the independently reviewed record
and trust observation before sampling, releases no boot ID on entropy
failure or uncertain cleanup, and re-reads the factory ID at every
transaction evidence boundary. A mismatch after a write is uncertain.
The caller supplies the exclusive entropy observer and durable storage
backend. This does not provision trust, authenticate physical identity,
prove entropy or durability, or authorize a TLS session. Tests use
SDK mocks and a fake store in separate host processes. No app_main
caller is installed and no physical device is modified.

FixtureEntropyObserver replaces the supplied source flags with paired
read-only ESP32-S3 register observations. It checks external isolation,
exclusive ADC and RF-disabled evidence before and after observation.
Inactive requires ADC clock off, reset asserted, SAR power zero and
digital mux off; the residual 8 MHz clock is allowed. Active requires
ADC clock on, reset deasserted, digital mux, SAR power 3, 8 MHz clock,
ADC timer and clock gate. Other states are unknown and denied. ADC
register reads are skipped when the sampled clock/reset state is unsafe.
Two equal snapshots do not prove continuous stability or prevent races
with other users. The independent whole-boot exclusion is mandatory.
Pinned S3 enable implementation does not explicitly deassert ADC reset;
physical confirmation of the active state is required, not a relaxed
predicate or additional register write. No RF-state proof, physical
entropy proof or startup caller is provided.

The observed lifecycle regression links the real register observer,
source owner and RNG sampler. Nine isolated mock scenarios cover the
normal sequence, preexisting unexpected state, absent isolation,
held reset, partial enable, transient isolation loss, RNG fault,
incomplete disable and post-disable revocation. Held reset produces
no ADC peripheral register read and no RNG read. A failed final
observation is cleanup_uncertain. The mock normal enable explicitly
deasserts reset; this is not evidence that the pinned SDK does so
on physical ESP32-S3. No actual invocation is installed.

The existing disarmed TLS QA image is compile-only. Its metadata verifier
rejects selected linked Wi-Fi, ESP-NOW, Bluetooth, PHY, IEEE 802.15.4,
ADC and bootloader entropy control entry points and active fixture
owners. SDK archives may still be compiled; only linked application
ELF text symbols are checked. This is a conservative selected-symbol
gate, not proof of all indirect calls, ROM/bootloader activity, peripheral
ownership or physical isolation. Generic esp_fill_random is allowed.
A future diagnostic image needs a separately reviewed profile and
explicitly different admission rules; do not weaken this baseline.

### Read-only hardware preflight evidence (offline)
The new reviewer consumes a bounded canonical ASCII JSON record with
schema 1 and scope TLS_QA_READ_ONLY_PREFLIGHT, exact commit, firmware
SHA256 and board ID, explicit boolean isolation/recovery/power flags,
and inactive/active/unknown source state. The exact reviewed SHA256
and expected identities are independently supplied. A consistent
record requires every flag true and inactive source. Exit 0 denotes
record consistency only, 1 an incomplete record, 2 malformed or
mismatched evidence. No flag is independently authenticated by this
tool. Do not create a real evidence record from synthetic fixtures.
The current disarmed firmware has no automatic register observer.
A separately reviewed read-only diagnostic and verified recovery
path are required before physical observations can be obtained.
No flash, ADC/RF activation, NVS write or TLS session is authorized.

The separate POWERWATCH_TLS_READ_ONLY_QA compile profile selects only
tls_read_only_qa.cpp. On app_main it observes the system/SENS/RTC fields
twice, never reads ADC peripheral registers, and emits exactly one
fixed inactive or unknown marker. It does not expose board identifiers,
read entropy, create trust records, start RF or TLS, or authorize any
operation. The passive state is not independent evidence of isolation.
The build metadata verifier distinguishes both exclusive QA profiles;
ordinary profiles exclude the new flag and passive symbol. Historical
Cardless artifacts require their matching verifier revision. The new
profile is compile-only, with no published firmware artifact and no
flash authorization. Actual ROM/bootloader startup and electrical
behavior remain outside the application symbol gate.

### Passive serial capture review (offline)
Use tools/review_tls_passive_log.py capture.log --expected-sha256
with an independently reviewed SHA256 of the exact capture bytes.
The bounded capture must contain exactly one informational
pw_tls_ro marker with inactive or unknown state. Duplicate or
malformed markers are rejected. Exit 0 means a consistent inactive
marker, 1 a consistent unknown marker, 2 invalid capture. The capture
is not a signed observation, proof of build identity, continuous
isolation, or proof that no other activity occurred. A separately
reviewed firmware hash, board identity, capture provenance and
recovery plan remain required. No hardware execution is authorized
and no real capture is supplied by synthetic tests.
