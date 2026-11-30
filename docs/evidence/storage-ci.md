# SD/NVS diagnostic compile and firmware artifact verification

- a639d4a469dfb0c7c0becd66f5ca361af4224685, run 46408056127: host, ESP-IDF target compile and retained artifact PASS.
- a962de377fbc576ead82044cee265ca0417d80fd, run 46408265518: host, ESP-IDF target compile, in-workflow artifact verifier and upload PASS.
- Both exact artifacts independently downloaded and verified using tools/verify_qa_firmware.py. Four offsets, 16 MiB flash and all six manifest entries PASS.
- a639d4a app: 303040 bytes; SHA256 b71f501bc4d031ff6dee25a3e84e9b6206ff31a00ef5c215710f86b1647b6524.
- a962de3 app: 303040 bytes; SHA256 f554b5d4bed48a5c4d6358e60f8d0effe57d002108ae1db3819fb3eadb876ab4.
- Separate build outputs have different hashes; no bit-for-bit reproducibility claimed.
- SD metadata and NVS schema probe have only been compile-qualified. No physical hardware, flash write, Wi-Fi activation or external integration tests.

Runs:
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46408056127
https://github.com/iSentinel/PowerWatch-ESP32/actions/runs/46408265518
