# Security for release builds

Development builds keep flash and NVS readable, so a board can be
re-flashed and inspected freely. Anyone with a USB cable can then read
the Wi-Fi password, the Shelly password and the Telegram bot token from
flash. Release builds close that hole with three ESP-IDF features, set in
`sdkconfig.release`.

| Feature | What it protects |
| --- | --- |
| Secure Boot V2 (RSA-3072) | The chip runs only firmware signed with your key. |
| Flash encryption, Release mode | Flash content cannot be read back or replaced over USB. |
| NVS encryption (HMAC scheme) | Secrets in NVS are encrypted with a key derived inside the chip. |

## This cannot be undone

The first boot of a release build burns eFuses: the Secure Boot key
digest, the flash encryption key and the HMAC key for NVS. After that:

- the board accepts only firmware signed with the same key;
- plain (unencrypted) firmware can no longer be flashed over USB;
- losing the signing key means the board can never be updated again.

Try the full procedure on a spare board first.

## One-time setup

1. Create the signing key outside the repository and keep a backup
   offline (for example on an encrypted USB stick):
   ```sh
   mkdir -p ../powerwatch-secrets
   espsecure.py generate_signing_key --version 2 --scheme rsa3072 \
       ../powerwatch-secrets/secure_boot_signing_key.pem
   ```
   The path is set in `sdkconfig.release`
   (`CONFIG_SECURE_BOOT_SIGNING_KEY`). Never commit the key.
2. Build with both defaults files:
   ```sh
   idf.py -B build-release -D SDKCONFIG=build-release/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.release" build
   ```
3. Flash the bootloader once with `idf.py -B build-release bootloader-flash`
   (the build prints the exact command), then the app with
   `idf.py -B build-release flash`. The first boot encrypts flash and
   burns the eFuses; this takes a while, do not cut the power.
4. Later updates go over OTA only (planned: `esp_https_ota` with the
   same signing key and rollback, see ROADMAP 0.9.0).

## Provisioning secrets with encrypted NVS

`tools/provision_wifi.py` writes a plain NVS image. With NVS encryption
on, the device expects an encrypted image, so for release boards either:

- generate the image with ESP-IDF `nvs_partition_gen.py encrypt` and the
  HMAC-derived keys (`--keygen --key_protect_hmac --kp_hmac_inputkey`),
  burning the same HMAC key into eFuse block 5; or
- provision the secrets on the device itself after the first boot
  (planned onboarding, ROADMAP 0.1.0).

## Flash layout

A release bootloader with Secure Boot and flash encryption is about
40 KiB (44 KiB signed), more than the 32 KiB that fit before the default
partition table. The partition table therefore sits at `0x10000` in
all builds (`CONFIG_PARTITION_TABLE_OFFSET`), and `nvs`, `otadata` and
`phy_init` follow it. The app slots did not move.

## Already in place

- TLS to Telegram and other HTTPS services checks the certificate chain
  (ESP-IDF bundle) and the host name, refuses redirects and limits the
  response size.
- Secrets are wiped from RAM after use (`secure_wipe()` in `pw_common`).
- Shelly is reached over plain HTTP with SHA-256 Digest, only inside the
  local subnet. Shelly does not offer TLS on the local network.
