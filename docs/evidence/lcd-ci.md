# LCD diagnostic target compile and retained artifact

GitHub Actions run 46407793026, commit 7299248a15408b2de66a8fb585aab29498add4a3: host and firmware jobs PASS, artifact upload PASS.
Downloaded exact artifact via gh run download and independently checked all 6 SHA256SUMS entries, SOURCE_COMMIT, target chip, 16 MiB flash, four flash offsets and bounds with tools/verify_qa_firmware.py from a962de3.
powerwatch.bin: 252784 bytes, SHA256 a134543063ab8294eb556b248a34f78830e624804288fe85b35e4d6f70efb45d.
Run: https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46407793026 .
Artifact retention 7 days. No signed release or physical board test.
