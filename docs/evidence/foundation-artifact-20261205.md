# Foundation artifact admission — 2026-12-05

Exact source: db583986f8cae9036b6f91da7593e82fa539a4b1.
Foundation CI run 47487596556: all five jobs passed.
Artifact 15918654515: 723962 bytes. ZIP SHA256:
8c8ac555066da486d79c7753d65dea29b58e779963228f5dfe41f83b972e6c43

Independent download verified against the GitHub artifact digest.
Seven files matched the expected inventory. The pinned verifier
validated six SHA256 manifest entries, commit, ESP32-S3 flash settings,
partition table and erased initial OTA metadata.

| Profile | Binary bytes | Evidence |
| --- | ---: | --- |
| Default foundation | 1088304 | Downloaded artifact |
| Local hybrid diagnostic compile | 1169152 | CI build log |
| HA-only diagnostic compile | 1104960 | CI build log |

Each app slot is 6291456 bytes. The default image uses 17.30%.
The diagnostic builds are compile-only and are not published artifacts.
The default app SHA256 is
f4120e026cfc8f6effa1eaafa4b3b72c5cc8144656383d4c5840a3f51a7d916a.

Artifact integrity is not a cryptographic firmware signature or proof of
physical boot. Runtime internal heap, PSRAM, task stack, LCD and Wi-Fi
remain unmeasured. A USB CDC device with VID/PID 1a86:55d3 was observed,
but not positively identified as the GEEK board. No serial port opened,
no reset, backup or flash operation attempted. Physical identification,
private recovery backup and explicit device acceptance remain required.

The default build keeps integrations disabled. Do not use this evidence
as authorization for OTA, real network calls or a production release.
