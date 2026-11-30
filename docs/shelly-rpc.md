# Shelly Pro 3EM read-only RPC

Reference: https://shelly-api-docs.shelly.cloud/gen2/ComponentsAndServices/EM/

Initial decoder accepts the direct HTTP GET response from /rpc/EM.GetStatus?id=0 (not JSON-RPC envelopes). Use the SDK cJSON component, at ESP-IDF v5.5.6 cJSON submodule b2890c8d76bbb64e710585ebc0a917196b9c67e7. No third-party source added to repository. Host QA compiles that actual dependency. Limit body to 4096 bytes and nesting to 8, reject duplicate top-level keys, invalid component ID, RPC error, trailing data, NUL and malformed JSON. Any nonempty component errors invalidate the entire observation; any nonempty phase error list invalidates that phase. Null, missing, nonnumeric and out-of-envelope voltages remain invalid, not zero. Valid zero is distinct from unavailable data. Alarm flags do not invalidate measurements. The initial 0–400 V acceptance envelope is a software sanity check, not a certified protection threshold.

No HTTP client, auth, discovery, read/write control or real Shelly request yet. Future transport must require explicit configured identity, bounded response, no redirects, and correct authentication. HTTP LAN traffic is not authenticated by TLS; measurement trust and digest auth are separate considerations. Offline boot smoke uses a synthetic JSON literal only. Hardware and real meter response acceptance remain pending.

## Outage transition semantics
Three consecutive distinct observations spaced at least 1 s, 15 s maximum freshness, with an explicit threshold supplied by the caller. Initial baseline is not a transition. Missing/invalid observations immediately invalidate a confirmed state. After loss of continuity, re-establish a baseline and mark the gap instead of inventing outage start/end timestamps or duration. No persisted history or notification delivery yet. These development defaults need actual meter cadence and owner qualification.
