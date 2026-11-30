# Waveshare ESP32-S3-GEEK

V1.1 schematic verified against vendor documentation. 16 MiB flash, 2 MiB quad PSRAM; 135x240 ST7789V LCD. Physical board revision and offsets still require hardware acceptance.

LCD: SCK 12, MOSI 11, CS 10, DC 8, RESET 9, BL 7. BOOT button GPIO0 active low (strapping pin; do not drive).
SD: CLK 36, CMD 35, D0 37, D1 33, D2 38, D3 34. Separate SPI or SDMMC driver to be qualified.
Do not write GPIO or SD in the initial diagnostics firmware. No claim of tested LCD/SD functionality yet.
