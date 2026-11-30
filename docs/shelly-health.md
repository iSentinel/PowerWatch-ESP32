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
