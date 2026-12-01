# Board qualification boundaries

The current only implemented profile is Waveshare ESP32-S3-GEEK,
with the existing V1.1 schematic baseline. It remains physically
unqualified. A larger PSRAM capacity alone is not a board identity.

| Capability | GEEK implementation baseline | 8 MiB PSRAM candidate |
|---|---|---|
| SoC | ESP32-S3 | Exact module and revision required |
| Flash | 16 MiB | Verify physical capacity and layout |
| PSRAM | 2 MiB, quad, 40 MHz configured | Exact capacity, bus mode, speed required |
| LCD | ST7789V, 135 x 240 | Controller, panel, offsets and orientation required |
| Input | GPIO0, active low, boot strap | Confirm input and strap constraints |
| MicroSD | Existing GEEK pin map | Confirm wiring, bus and safe probe |
| OTA | Two 6 MiB slots | Independent flash capacity/layout validation |
| Status | Compile and host QA; physical pending | Not implemented or admitted |

The permanent host test compiles the actual board constants and
checks the known pin allocation for duplicates and range, then
checks the current SDK defaults and declared partition bounds.
It is a consistency regression against the existing profile, not
an independent vendor schematic audit or a physical identity test.

A new profile needs a named board and module revision, manufacturer
schematic/pinout, independent pin map and SDK configuration, flash
partition and artifact verification, safe boot/recovery plan,
separate CI and owner-supervised hardware acceptance. No reuse of
GEEK pin assignments merely because the SoC is the same. Do not
select a different board by detected heap size; the usable PSRAM
heap is not necessarily the installed physical capacity. No changes
to current pins, flash configuration or runtime admission in this
increment. Follow hardware-acceptance.md before any actual flash.
