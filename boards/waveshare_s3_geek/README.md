# Waveshare ESP32-S3-GEEK

V1.1 schematic verified against vendor documentation. 16 MiB flash, 2 MiB quad PSRAM; 135x240 ST7789V LCD. Physical board revision and offsets still require hardware acceptance.

LCD: SCK 12, MOSI 11, CS 10, DC 8, RESET 9, BL 7. BOOT button GPIO0 active low (strapping pin; do not drive).
SD: CLK 36, CMD 35, D0 37, D1 33, D2 38, D3 34. Separate SPI or SDMMC driver to be qualified.
Current diagnostics drives LCD and reads GPIO0 after boot, initializes NVS without automatic erase, and probes SD metadata without filesystem or sector writes. No physical LCD/SD functionality is qualified yet.
