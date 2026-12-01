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

## Candidate: Waveshare ESP32-S3-LCD-1.47 (non-touch)

2026-12-01 research checkpoint. Candidate selected for a similar
small SPI display, microSD and larger reported memory. This is not
a supported board. Do not confuse it with LCD-1.47B or Touch-LCD-1.47.

Sources:
- https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47
- https://www.waveshare.com/product/esp32-s3-lcd-1.47.htm
- https://esp3d.io/esp3d/version-3x/hardware/esp_boards/esp32-s3/esp32-s3-lcd-1_47/
- https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/peripherals/gpio.html
- https://documentation.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/schematic-checklist.html

Vendor search excerpts indicate 172 x 320 pixels. Direct vendor
wiki and product page retrieval returned HTTP 403; the exact
manufacturer schematic/revision is not verified. The retrieved
ESP3D community reference reports ESP32-S3R8, 16 MB flash, 8 MB
octal PSRAM, ST7789 SPI LCD, microSD and native USB rather than a
USB-UART bridge. These are candidate facts, not measured hardware.

| Peripheral | Existing GEEK | LCD-1.47 candidate (community reference) |
|---|---|---|
| LCD clock / data | 12 / 11 | 40 / 45 |
| LCD CS / DC / reset / backlight | 10 / 8 / 9 / 7 | 42 / 41 / 39 / 48 |
| SD clock / CMD | 36 / 35 | 14 / 15 |
| SD D0 / D1 / D2 / D3 | 37 / 33 / 38 / 34 | 16 / 18 / 17 / 21 |
| RGB | Not part of current profile | 38 |
| Display | 135 x 240 | 172 x 320 |
| PSRAM mode | Quad | Octal (candidate) |

The Espressif GPIO guidance reserves GPIO33–37 for octal memory
on S3R8. The existing GEEK SD map conflicts with all five of
those pins. Never create an 8 MiB profile by merely changing
PSRAM mode or capacity. GPIO45 is a strapping pin; its use as LCD
data requires schematic and boot-state review. GPIO26–32 are
conservatively excluded from application pin assignments in the
host fixture. The conflict test also rejects duplicates and
nonexistent GPIO numbers. The community map is partial: button,
USB, strapping, panel offsets, backlight polarity, SD power and
electrical limits remain unqualified. Passing the fixture does
not establish output direction capability or peripheral safety.

The current 135 x 240 raster and GEEK storage/display drivers
must not be reused as-is for the different panel and SD wiring.
Before implementation, verify the exact manufacturer's schematic,
board revision, memory bus and native USB recovery route. Then
add a separately selected board profile, dedicated configuration,
board-specific raster and peripheral checks, independent CI and
owner-supervised physical tests. No flash or boot configuration
changes are made by this documentation and host fixture.
