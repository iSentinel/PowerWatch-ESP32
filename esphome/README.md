# PowerWatch on ESPHome

Firmware for the same boards, built with [ESPHome](https://esphome.io)
instead of our own ESP-IDF project. It reads a Shelly Pro 3EM, shows the
voltages on the screen and posts power changes to a Telegram channel.

**Status:** both firmwares build and the shared code passes its tests. The
firmware has not run on a real board yet. The native firmware in `main/`
stays in the repository and is not changed by this build.

| Board | File |
|---|---|
| Waveshare ESP32-S3-GEEK, 135x240 | `powerwatch-geek.yaml` |
| Waveshare ESP32-S3-LCD-1.47 (no touch), 172x320 | `powerwatch-lcd147.yaml` |

## What you need

- The board, the Wi-Fi router and the reference device on backup power.
- A Shelly Pro 3EM fed from the watched mains, with a password set.
- A Telegram bot that may post to your channel. The board needs its own bot:
  if Shelly Voltage Telegram runs with the same token, commands fail in both.
- A computer with Python 3.12 or newer, 3 GB of free disk space and a USB
  cable.

## Install

Run everything in this folder:

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
cp secrets.example.yaml secrets.yaml    # then put your values there
.venv/bin/esphome run powerwatch-geek.yaml
```

On Windows use `.venv\Scripts\pip` and `.venv\Scripts\esphome`. For the
other board use its file name. The first build downloads the compiler and
takes several minutes.

Before the first flash save the old contents of the board, see
[hardware acceptance](../docs/hardware-acceptance.md). The first
installation needs USB; later `esphome run` offers to update over Wi-Fi.

`secrets.yaml` and the built firmware contain your passwords. Do not send
them to anyone. To change a password, edit the file and install again.

### Confirm the installation

The board cannot check how the devices are powered, so you have to. In
`secrets.yaml` both answers are `false` at first. Set each to `true` only
after you have checked it:

| Setting | Write `true` when |
|---|---|
| `direct_mains_verified` | Shelly gets power directly from the watched mains, without a UPS or battery |
| `reference_independent` | the reference device and the Wi-Fi keep working during a power cut |

A simple check: switch off the power that feeds Shelly. Shelly must
disappear from the network, and the reference device must still answer.

Until both are `true`, the screen shows the voltages, but the board does not
report «Нема світла?» and does not use Telegram. Install the firmware again
after the change.

## What you see

- **Screen:** power state, when it began, three voltages, Wi-Fi and `TG`
  (green: working, amber: waiting, red: stopped). «Нема світла?» means that
  Shelly is silent while the reference device answers.
  An amber voltage is too low or too high, see "Voltage limits".
  The white line is the next planned change, see "Outage schedule".
- **BOOT button:** turns the screen light on and off.
- **Web page:** `http://powerwatch-geek.local`, user `admin`.
- **Telegram:** messages in the channel, and commands for admins in a private
  chat with the bot. `/help` lists them, see also
  [the Telegram description](../docs/telegram-policy.md).
- **Log:** `esphome logs powerwatch-geek.yaml`.
- **Home Assistant:** finds the board by itself; it is not required.

Without the home Wi-Fi the board opens its own network with a settings page.

### Settings in Telegram

An admin can change the voltage limits, the quiet hours and the time of the
evening message without a new installation: `/settings` in the private chat
shows the values and the commands. Such a change is stronger than the same
line in the file of your board. `/defaults` returns to the file.

Before work on the wiring send `/maintenance 60`: the channel gets no messages
for 60 minutes. `/maintenance off` ends the pause.

### Voltage limits

Voltage below 207 V is marked as low and above 253 V as high: in amber on
the screen and with a word in Telegram. These are 230 V plus or minus 10 %.
For other limits add two lines to `substitutions` in the file of your board
and install again:

```yaml
  voltage_low: "198"
  voltage_high: "242"
```

When the voltage stays outside the limits for 15 seconds, the bot sends a new
message to the channel, at most once in 10 minutes. When it is normal again,
only the text of that message changes, without a sound.

The limits only concern the voltage. They do not change when the board reports
a power cut.

### Quiet hours

From 23:00 to 7:00 in Kyiv new channel messages arrive without a sound, also
the ones about a power cut. For other hours add a line to `substitutions` in
the file of your board and install again. `""` keeps the sound on all day:

```yaml
  quiet_hours: "22-8"
```

### Evening message

At 22:55 in Kyiv the bot sends a message about the day to the channel: the
lowest, average and highest voltage of every phase and the time without power.
For another time add a line to `substitutions` in the file of your board and
install again. `""` turns the message off:

```yaml
  day_report: "21:30"
```

If the first reading of the day came later than 0:15, the message says when.
It is sent once a day and never repeated, so it can be missing if the
connection breaks at that moment. `/today` shows the same text at any time,
and `/week` shows the last 7 days.

### Outage schedule

Works for Kyiv. Find the group of your address on the
[DTEK page](https://www.dtek-kem.com.ua/ua/shutdowns), write it in
`secrets.yaml` in quotes and install again:

```yaml
outage_group: "1.1"
```

If your `secrets.yaml` is older than this setting, add the line yourself.
Write `""` if you do not need the schedule.

| Screen | Meaning |
|---|---|
| `Вимк. з 11:30` | the next planned outage begins at 11:30 |
| `Увімк. з 21:00` | the planned outage ends at 21:00 |
| `Вимк.? з 20:00` | an outage is possible from 20:00 |
| `Екстрені вимк.` | emergency outages, the schedule may not apply |
| no line | no change is planned, or there is no schedule for today |

The Telegram message and `/schedule` list the hours for today and, when they
are published, for tomorrow. During emergency outages they say so and still
show the hours.

Up to 30 minutes before a planned outage the bot also sends a message to the
channel with its start and end. There is none for an outage that is only
possible, while there is no power already, or when the board could not check
the schedule for an hour. It follows the quiet hours and is never repeated.

The schedule is a forecast. The board reports a power cut only from its own
measurements. The board asks every 10 minutes for a
[public copy of the DTEK schedule](https://github.com/uapowerguardkit/outage-data-ua),
which volunteers keep and which can be late. If the download fails, the
last schedule stays until its day is over.

### Healthchecks

If the board loses its power or internet, it cannot tell you. The free
service [Healthchecks.io](https://healthchecks.io) can: the board sends it a
signal every 5 minutes, and the service warns you when the signal stops.

1. Create a check there with the period 5 minutes and the grace time
   10 minutes, and choose how it warns you.
2. Copy the last part of its ping address to `secrets.yaml` and install again:

```yaml
healthchecks_uuid: "01234567-89ab-cdef-0123-456789abcdef"
```

If your `secrets.yaml` is older than this setting, add the line yourself.
Write `""` if you do not need it.

A power cut at home is not a fault, so the signal goes on while the board and
the Wi-Fi have power. If the Telegram bot is turned on but has stopped, or has
not started within 10 minutes, the board reports a fault. The service learns only that the board works, not the
voltage or the power state.

## History on microSD (LCD-1.47 only)

The non-touch LCD-1.47 profile enables local recording. The GEEK profile
does not use this wiring. The [Waveshare schematic](https://files.waveshare.com/wiki/ESP32-S3-LCD-1.47/ESP32-S3-LCD-1.47_schematic_diagram.pdf)
assigns SDMMC CLK/CMD to GPIO14/15 and D0/D1/D2/D3 to GPIO16/18/17/21.
This feature still needs physical acceptance.

1. Use a backed-up FAT32 card with free space. Insert it with power off.
   The logger never formats the card or removes files.
2. Check **Історія microSD** on the local web page or in Home Assistant.
   `recording` means the last row was written and closed. `mount failed`
   includes an absent card or unsupported filesystem. `write failed`
   includes a full card or incompatible CSV header. Both retry after a
   minute. `task failed` means the worker could not start.
3. Power off before removing the card. Open `PWATCH/YYYYMMDD.CSV` in a
   spreadsheet. Files rotate at UTC midnight on the next write. Before
   clock sync the file is `PWATCH/UNSYNC.CSV` with a blank UTC field.
   The random boot ID and uptime distinguish sessions. Archive files
   manually before the card fills.

```csv
utc,boot_id,uptime_ms,l1_v,l2_v,l3_v,supply
2026-12-31T14:03:00Z,1234abcd,65000,230.1,0.0,228.3,partial
2026-12-31T14:04:00Z,1234abcd,125000,,,,unknown
```

These examples show a measured zero and missing data. Supply follows the
confirmed measurement policy (present, partial, absent or unknown). A missed
poll or suspected outage is insufficient to record measured zero. The
worker samples the latest snapshot about once per second and logs once per
minute or on a supply or clock-sync change. Timestamps indicate the time of
logging. Short changes between checks can be missed. There is no backfill
during media failures. An interrupted last row is separated on the next
append. Ignore incomplete records. A damaged header requires manual recovery.
CSV files contain unencrypted measurements. The dashboard does not import
these files. Remove the `powerwatch_history` section to build without logging.

### Hardware check for issue #13

Use an isolated channel or disable Telegram. Verify missing-card boot,
then compare known three-phase readings with the display and CSV. Confirm
that a network gap produces blanks. Reboot and check that earlier rows
remain with a new boot ID. Test a full spare card and interrupted write.
Record the build SHA, card, free heap, reset reason and whether the LCD,
Shelly polling and notifications continue throughout.

## Updates and recovery

New firmware is kept only after 10 minutes of work with at least one good
Shelly reading. If the board restarts before that, the previous version
comes back. After 10 unfinished starts in a row ESPHome opens a safe mode
in which only Wi-Fi and updates work.

### New ESPHome versions

`requirements.txt` holds the exact version. Dependabot checks for a new one
every working day and opens a pull request, and GitHub builds both boards
with it. If the build passes, read the "breaking changes" of that version
in the [ESPHome changelog](https://esphome.io/changelog/), merge, then run
`git pull`, the `pip install` command above and `esphome run`.

A passed build does not prove that the board works, so nothing is merged or
installed without you.

## How it is made

| Part | Where it comes from |
|---|---|
| Wi-Fi, updates, web page, clock, screen driver, log | ESPHome |
| Shelly password check, outage rules, ping check, Telegram | `../components`, shared with the native firmware |
| Connection between the two, screen layout | `components/powerwatch_monitor` |
| Replacements for native Wi-Fi, clock and settings code | `idf/powerwatch_shared` |

ESPHome can send web requests, but it has no Digest login, which Shelly
needs, and no protection against duplicate Telegram messages. That is why
this code is shared and not replaced.

## Differences from the native firmware

New here: updates over Wi-Fi, a web page, Home Assistant, the own network
for recovery and the LCD-1.47 board.

Not here:

- passwords in a separate settings image: here they are part of the
  firmware, so changing one needs a new installation;
- a crash dump in flash: only the restart reason is shown;
- the native color test page and SD diagnostic probe.

Not in either firmware yet: a voltage chart longer than a day.
The native firmware has neither the outage schedule, nor Healthchecks, nor
quiet hours, nor the evening message.

Switching between the two firmwares needs USB, because they divide the flash
memory differently. Settings and the last Telegram message are not carried
over.
