# Cardless LCD raster qualification

Host and target CI run 47526891325 passed all five jobs on
95b30d0783a3299b55b71ddda2ae0113a1de3c22.
Independent QA job job_01M939RBC1004MZA5AVQBEX16T passed.

Artifact 15935507536 was independently downloaded and checked.
ZIP SHA256:
8ccf06ff65b7855e866f73fac2afe7c3b7009196a31e748c0c666b41fa5e617a
Application SHA256:
417d9a5ede2ff63185d81fe066ac875234244deaa3bc175147d380c42b2b8c2b
Application size: 1089056 bytes. The exact commit, checksum manifest,
partition table, flash settings and initial OTA metadata passed
the reviewed artifact verifier. Unsigned, not flashed.

Native C++17 raster regression with AddressSanitizer,
UndefinedBehaviorSanitizer, leak detection and strict compiler
warnings passed. Twelve logical frames across all eight supported
band heights preserve pixel parity and buffer guards.
This is host raster evidence, not physical LCD/DMA, memory pressure,
button electrical timing or flicker acceptance. All physical
acceptance items remain NOT RUN.
