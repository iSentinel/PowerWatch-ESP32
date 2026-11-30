# Shelly reachability as a power-availability signal

Owner requested considering Shelly unreachability as loss of electricity.
Implement opt-in inference only if Shelly is directly powered by the
monitored mains and the ESP32 and reference device remain powered on
backup. Require confirmed, fresh ICMP failure for the configured Shelly
and confirmed fresh reachability of a distinct, independent reference
(e.g. router). The existing ping policy requires three consecutive
observations. A local error, stale state, lost network or missing reference
is unknown, not an outage. A fresh confirmed RPC observation takes
precedence; a returning ping alone does not confirm measured recovery.

Suspected outage is a separate evidence category, never a fabricated
zero-voltage sample, measured MainsState or measured outage duration.
Dedicated power-availability Healthchecks check may receive /fail for
suspected outage, measured partial or measured absent, and regular
success for measured all-phase present. Device-liveness monitoring is
separate. Unknown sends neither signal in this policy; a remote missed
heartbeat may itself mark the check down, but is not proof of grid loss.
No SvitloBot heartbeat from inferred evidence.

Current implementation is pure host policy. It assumes inputs are
fresh, confirmed and bound to explicitly configured distinct targets.
Existing ping worker supports only one target; the dual-target runtime,
safe topology configuration, integration dispatch, hardware tests and
user-facing labels remain open. No actual network packets, credentials
or external Healthchecks calls were used. Direct-mains topology must be
verified by the owner; do not alter electrical wiring for software QA.

## Paired worker increment
One boot-lifetime task owns either single-target or paired probing, not
both. The paired mode checks two distinct private same-subnet addresses
sequentially, with 20 s spacing after each completed pair. Any local
error invalidates both results; cleanup failure latches the owner.
An opposite sample invalidates a previously confirmed state after
the pair returns; the new state requires three confirmations. Snapshot
publication expires after 3 s. The cooperative 3 s pair budget is checked
at return, not a hard SDK deadline. Explicit topology and RPC identity
binding remain separate prerequisites. Disabled boot smoke sends no packets.

## Hybrid evidence binding
A disabled-by-default configuration model binds the exact configured meter
and reference IPs to both worker snapshots. A fresh RPC response must agree
with the confirmed state; changing/invalid readings remain unknown instead
of falling back to stale reachability evidence. The bound meter IP is not
cryptographic identity. Fresh paired evidence may infer a suspected outage
only when RPC data is unavailable and the topology requirements are met.
The dedicated power-check settings bridge enables only Healthchecks, and
only with a valid UUID and known signal. No periodic dispatch or persistent
configuration is wired yet. Boot smoke exercises only disabled admission.

## Persistent profile v1
56-byte little-endian PW HC record (magic PWHC), version at byte 4,
flags at 5 (enabled/direct mains/independent reference), zero reserved
bytes 6–7, meter IP at 8, reference IP at 12, 36 ASCII UUID bytes at 16,
CRC32 at 52. Disabled profile must have zero flags and payload. Enabled
profile requires distinct private IPv4 targets and a valid UUID; topology
flags are explicit owner attestations, not hardware detection. CRC is
not authentication or encryption. NVS namespace pw_hybrid, key profile,
read-only access with explicit admission. Missing/invalid records do
not activate anything. UUID is confidential and must not be logged.
No writer, private provisioning, auto-start or physical NVS QA yet.

## Supervisor bridge
A single configured HybridSupervisor owns an immutable profile copy and
the dedicated Healthchecks scheduler (60 s interval). Its step API accepts
fresh paired/RPC snapshots and network/time admission, cancels on changed
endpoint or lost gates, and drains the completion before another submit.
Monotonic regression latches the supervisor and requests cancellation.
The target step adapter collects real worker snapshots, checks STA readiness
and requires both external trusted-time admission and local clock plausibility.
No SNTP-only trust shortcut. Host QA uses the real mailbox with a synthetic
driver and no API calls. The target boot smoke uses an unconfigured instance.
Periodic task startup, worker provisioning and qualified time admission are
still required. A cancellation cannot undo a request already received remotely.

## Private offline provisioning
For a fresh, unconfigured device only, on a trusted local workstation:
```sh
python3 tools/provision_wifi.py --idf-path /path/to/esp-idf --output private-provisioning --hybrid
```
Add --direct-mains and --independent-reference only after independently
verifying the actual topology. Credentials, addresses and dedicated UUID
are entered at hidden prompts, not arguments. Combined image contains
Wi-Fi and hybrid blobs, is unencrypted, and is written only into a new
0700 directory with 0600 image. Do not commit, upload or overwrite an
existing device NVS partition. The generator never flashes a device.
Same-subnet admission remains enforced at runtime; this tool cannot
verify actual topology, device identity or independently trusted time.
Shelly Digest credentials and runtime activation are not included.

## Shelly Digest configuration
Add --shelly to --hybrid in the private fresh-device generator to include
IP-bound Digest credentials. The 240-byte PWSH v1 record holds realm/password
lengths at 5/6, reserved byte 7, IPv4 at 8, 96-byte realm at 12, 128-byte
printable ASCII password at 108 and CRC32 at 236. Read-only NVS
pw_shelly/profile rejects wrong target, malformed or missing records.
RAM buffers are cleared on failure/destruction. This does not provide
encryption at rest or guarantee secure erasure of flash. Never upload the
combined private image. No automatic worker startup.

## Development local activation
CONFIG_POWERWATCH_LOCAL_HYBRID defaults to n. A separately built opt-in
firmware can load the profile after supported settings and admitted STA
startup, then waits for both private same-subnet targets. Only after
valid IP-bound credentials does it start paired ICMP and Shelly RPC.
It uses the same hybrid LCD projection. The owner is boot-lifetime;
a partial startup failure latches it and suppresses the hybrid display,
but any already-started worker may continue until reboot. No automatic
retry of task creation and no external Healthchecks/SNTP/Telegram.
The default CI artifact keeps local hybrid disabled; the opt-in
configuration must be built and separately qualified before hardware
testing.

## External lifecycle admission
PowerCheckRuntime is a separate explicit, boot-lifetime supervisor owner.
It starts the HTTPS worker once only after local runtime, network,
independently trusted time and transport qualification gates are open.
The target adapter additionally checks STA readiness and clock plausibility.
Loss of admission cancels and drains existing work; monotonic regression
or worker startup failure latches the runtime. Caller must continue stepping
after gate loss. It does not establish trusted time or qualify TLS by itself.
No automatic external startup is wired into the main loop; default smoke
uses a disabled instance. No endpoint requests in host QA.

The HTTPS worker independently rechecks local STA readiness and clock
plausibility after dequeue, before starting the SDK call. This closes
the stale-admission window at dequeue, not every race during a network
operation. External time trust and transport qualification still belong
to the exclusive supervisor. A request already received by the remote
service cannot be undone by cancellation.
