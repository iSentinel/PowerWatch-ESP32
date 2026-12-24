# GEEK monitor display

Development layout: 135 x 240 RGB565, dark background, Ukrainian power state at top, three L1/L2/L3 voltage panels and Wi-Fi indicator at bottom. Uses an original minimal 5x7 Latin/Cyrillic alphabet and 2x scaling for voltage values. Status, heading, voltage unit and Wi-Fi indication are localized to Ukrainian; phase identifiers remain L1/L2/L3. This is an initial compact UI, not a final visual acceptance. A valid zero displays 0.0 В; missing, invalid or stale values display --.- В. PENDING distinguishes a fresh complete sample that differs from confirmed mains state. UNKNOWN is not a power outage. Wi-Fi indication means fresh local network readiness, not Internet or Shelly reachability.

The renderer writes at most eight rows (2160 bytes) into the existing DMA buffer, waits for transfer completion before reusing it, and disables rendering after uncertain transfer. The diagnostic color pattern is retained; the button distinguishes short and long presses on release. The monitor is selected by a debounced long BOOT press (at least 1 s, on release); a short press toggles backlight. Boot-held button is ignored. The color pattern is the first page on a board without the local monitor (first hardware acceptance); when the local monitor runs, the voltage page is first. Only changed monitor models are rendered, no more often than every 500 ms, and stale measurements display unknown. No render while backlight is off. Wake refreshes before illuminating. No integration is enabled by the button. During physical acceptance, verify panel orientation, byte order, inversion, text legibility, measured refresh latency, DMA completion, resource use, no flicker and stable display with lost network. Keep a diagnostic fallback and test with synthetic values before accepting live data.

## Hybrid evidence
A separate amber two-line ЙМОВІРНО / НЕМАЄ СВІТЛА state uses three
unknown voltage placeholders, never measured zero. A dedicated projection
validates target binding and freshness using the same hybrid policy as
Healthchecks. Invalid configuration or lost evidence falls back to
unknown; changing fresh measured data remains pending. All six localized
status glyph paths are host-tested. Main boot smoke is disabled; the
configured hybrid UI path and physical acceptance remain open.

## State start time and Telegram mark
Under the status the voltage page shows when the state began, in Kyiv
time: «З 14:05», or «НЕМАЄ СВІТЛА З 14:05» for a ping-based outage
(`monitor_since.hpp`). "No power" and "probably no power" count as one
state, and a short unknown gap does not reset the time. Nothing is shown
until the clock is set by SNTP. In the bottom right corner a «TG» mark
shows the Telegram bot: green working, amber starting or waiting, red
locked; no mark when Telegram is off.
