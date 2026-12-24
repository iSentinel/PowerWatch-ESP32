# Reliability: watchdog, restarts and crash dumps

The device runs without anyone watching it, so it must recover from
faults by itself. This page explains what happens when something goes
wrong and how to read the logs.

## Settings (`sdkconfig.defaults`)

| Setting | What it does |
| --- | --- |
| `CONFIG_ESP_TASK_WDT_PANIC=y`, `..._TIMEOUT_S=30` | If a watched task does not report for 30 s, the chip resets. |
| `CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH=y` | After a crash, a dump is kept in the `coredump` partition. |
| `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` | A new OTA image that never confirms itself is rolled back. |
| `CONFIG_ESP_BROWNOUT_DET=y` | Reset on a supply voltage drop instead of running unstable. |

Watched tasks: the main screen loop, `pw_wifi`, `pw_shelly` and
`pw_supervisor`.

## Restarts (`components/reliability`)

- `restart_for(reason)` saves the reason in RTC memory, waits and
  restarts. The first 5 restarts in a row wait 3 s; after that the device
  waits 1 hour between tries, so a lasting fault does not cause a fast
  reboot loop. The counter resets after 10 minutes of healthy work and on
  power loss.
- The supervisor task (`main/supervisor.cpp`) checks every 5 s whether
  Wi-Fi has stopped or the Shelly worker has locked itself after an
  uncertain error. These modules do not retry by themselves. If one stays
  stopped for 5 minutes, the supervisor restarts the device.
- Telegram never restarts the device. A failed send or startup check only
  sets a pause (1, 5, then 30 minutes, or as long as Telegram asks). If
  the bot locks itself (damaged record, failed NVS write), it starts again
  by itself after 30 minutes. The screen and Shelly polling keep working.
- After 10 minutes with every module working, the supervisor marks the
  boot healthy: the restart counter is reset and a new OTA image is
  confirmed. When the local monitor runs, it also waits for the first good
  Shelly reading (this proves Wi-Fi works too), so a new firmware that
  cannot reach Shelly is never confirmed and is rolled back.
- Crashes and watchdog resets count like planned restarts: after 5 in a
  row the board waits 1 hour before starting again, so a crash loop does
  not spin.
- If the Telegram task makes no progress for 5 minutes (frozen inside a
  network call), the supervisor treats it like a stopped module and
  restarts the board after the 5-minute grace (`telegram_stuck`).
- LCD and button faults also restart the device. A wrong board (memory
  size mismatch) or a failed offline check does not: a restart cannot fix
  those, so the boot just stops with an error in the log.

## Reading the logs

Each boot prints one line:

```
pw_reliability: reset=software saved_reason=shelly_latched restarts_in_a_row=1
```

`reset` is the chip's own reason (`power_on`, `software`, `crash`,
`task_watchdog`, `brownout`, ...). `saved_reason` is the reason given to
`restart_for()` before a software restart.

To read a crash dump after `reset=crash`:

```sh
idf.py coredump-info
```

## Boot smoke checks

`CONFIG_POWERWATCH_BOOT_SMOKE` (default on) runs the offline module checks
from `main/boot_smoke.cpp` at boot. They are tests, not device logic:
turn them off for field builds.
