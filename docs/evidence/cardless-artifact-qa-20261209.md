# Retained cardless QA artifacts — 2026-12-09

Status: PASS (CI, independent integrity and profile checks only).
Physical hardware, authenticated network delivery and flash approval:
NOT RUN.

Source commit: af5492c45723a4212d9b4f1b2d8c9f48a761af7a.
GitHub Actions run: 48355186743 (6/6 jobs PASS).
Independent verifier source: 196194f824d16778ff7763bb12b2bfe93a1b3f54.
Gateway job: job_01M9DVXQ1J00WKTYAEWX7263A7, exit 0.

| Field | Foundation | Cardless Local |
| --- | --- | --- |
| CI job | 148486306015 | 148486306145 |
| Artifact ID | 16310736068 | 16310331367 |
| ZIP SHA256 (GitHub API, not independently hashed) | 3cf4c6ab34f0e5cb43cab13b25a9ecb9c17eebede3ce6ca115bbb256b373b104 | 113c9d4e153b4069304a7b0d2d810da9e913987347ffb502042e32697b005bd4 |
| App bytes | 1093936 | 1094032 |
| App SHA256 | b8517168bb2f4d4d27890ab0c1a6fc7ed7a3bd4f93d9f4e913b25e81bdd5bbe1 | a8695fddfdf329818b1f1b84b9686c3711c55c58a20fa8752ca38bea3faad870 |
| Manifest SHA256 | 350bb85408121722a7a8439502605b171da04d0382ebcb8928e67d4565e17484 | 4637f8f93a78f36a25f1479b09aa9f505a044e0aea7861f65ab1cb42cf2128cc |
| Manifest entries | 6 | 8 |
| Independent manifest match | PASS | PASS |
| Flash layout and source | PASS | PASS |
| Cross-profile rejection | PASS | PASS |

Effective Cardless sdkconfig SHA256:
b118597d6d9245ddc20fef76c8ce584d8f8d7b4ddb177f657adab97299149aee.
Local Hybrid enabled, both history options and SD probe disabled;
all optional diagnostic options in the profile are disabled.

The expected manifest bytes were reconstructed from the six or eight
ordered SHA256 lines in each corresponding trusted CI job log (one
newline after each). They matched the downloaded manifests byte for
byte. Every extracted file was verified independently with sha256sum
and the repository verifier using the expected manifest digest.
The archive digest above is API metadata, not a local ZIP hash.

The separate profiles are unsigned QA builds. Cardless Local can start
local ICMP and read-only Shelly RPC when separately provisioned; it does
not start external Telegram or Healthchecks. Do not substitute one
profile for the other. No board identification, flash backup, hardware
flash, power-loss test or production change was performed. Physical
acceptance remains NOT RUN. Temporary verification files were removed.
