# Exclusive worker build and host regressions

9499721e53ad87d054c5816bd0d87ccc0d58eab0, run 46419011349: host and firmware CI PASS. Exact artifact downloaded and independently verified (source, SHA256 and Flash layout).
Application: 1059216 bytes; SHA256 2f4be39e885a7df35c9f8ddea110e55e99ef7e0b2005d4062c6150a593d4dfd5.
Host mailbox QA: 1000 cross-thread handoffs, cancellation and uncertain cleanup lock PASS.
f9972a1: runtime supervisor host tests PASS. 3f3534a: ping policy 36 assertions PASS; full host regression PASS. Their target CI was still running at observation.
No physical worker startup or actual network requests. No signed release.
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46419011349
