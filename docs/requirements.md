# Requirements

## Requirements

These apply to every milestone.

| Area | Requirement |
| --- | --- |
| Purpose | Standalone bedside noise generator for tinnitus, replacing the phone running myNoise. |
| Sound | Brown (favourite) and gray noise, with slow automatic variation like myNoise's Animate. |
| Volume | **MANDATORY, top priority:** at power-on the volume MUST be the last level set, including after unplugging. A knob position or a setting stored in software are both acceptable. One control for both loudspeakers. |
| Input | With the screen: see [milestone 3](#milestone-3-display-and-input). Without it: BOOTSEL (test modes). A mono potentiometer (reading method not yet tested) and a push button are options. |
| Display | Waveshare Pico-LCD-1.3. Optional for the device to work. |
| Output | Works with the two included loudspeakers only, on the audio board's speaker header. No headphones, so the case needs no headphone jack opening. |
| Power | USB, with the Pico at the bottom of the device. No batteries, no remote. |
| Language | C++. |
| Watchdog | **MANDATORY:** the firmware MUST run with the hardware watchdog enabled, so a hang reboots the device. |

### Volume persistence

Applies when the volume can be changed at run time and is stored in software. On/off switches are part of the setting, except the master's: it is never saved, so switching it never writes to flash, and the device always starts with it on.

- The values in `tuning.h` are starting values: saved settings replace them, also after flashing new firmware. Saved settings are dropped if a fader name changes (a channel or animation fader is added, removed or renamed), or the flash is erased (`picotool erase`, then flash again).
- A bar is saved as the value it shows, not as its level, so a changed range keeps the setting. At boot it takes the nearest level.
- Do not write to flash on every step: turning the volume through several levels would cause many writes. Save once, `SAVE_DELAY_S` after the last change (a starting value, not measured).
- If the power is cut within that time, the last change is lost and the device starts at the previously saved volume.
- Append each value to the next free slot and erase only when the sector is full. At boot, read the last valid entry.
- Alternate between two sectors, so a power cut during an erase leaves a valid copy.
- The watchdog timeout must exceed the longest blocking operation, including a sector erase (timings in [Audio buffering](#audio-buffering)).

## Milestone 1: noise

Noise generation with the BOOTSEL button as on/off, at a constant volume.

## Milestone 2: audio samples

Mix QOA-encoded samples from flash with the generated noise.

- Flash: the samples are in the [sample library](#sample-library-and-selection).
- Rain loop: crossfaded at the seam, at most `LOOP_MAX_S` long (a longer recording is cut).
- Thunder: soft, distant rumbles at random intervals.
- Sample preparation: `sounds/qoa/make-qoa.sh`, steps in [sounds/README.md](../sounds/README.md). The gain is applied before encoding, not in the firmware.
- Playback rate: the rate of the samples (`rate_hz` in their `.info` file). Nothing is resampled at playback.
- Pre-emphasis: optional, off by default (`PREEMPHASIS` in the script, undone by the firmware).
- Level matching: every source has a base gain `match_db`, applied before the volume control, so the sources sound equally loud: the brown noise is the reference. The samples have it in their `.info` file, the generated brown noise in `sounds/noise.info`. The mixer MUST use it. It is computed by `sounds/processing/loudness.py` (ISO 532-1). No base gain is above 0 dB, and the build checks it. Each source also has a manual level in `tuning.h`. A soft limiter on the sum handles peaks that add up. Background: [theory.md](theory.md).
- The `MASTER VOLUME` control applies to the mixed output.

### Audio buffering

Buffered audio covers the pause in flash access while the volume is written. Timings are from the W25Q32RV datasheet (AC characteristics), for the 133 MHz STR / 84 MHz DTR version, typical and maximum.

- Page program (tPP): 0.25 ms typical, 2 ms maximum. 4 KB sector erase (tSE): 30 ms typical, 240 ms maximum.
- Normally keep a short queue, so a level change is heard quickly (`QUEUE_FRAMES`), and lengthen it just before an erase (`ERASE_QUEUE_FRAMES`, both in [piconoise.cpp](../src/piconoise.cpp)).
- During `flash_safe_execute`, DMA must play from SRAM without relying on an interrupt handler.

## Milestone 3: display and input

Use the display and its input controls. The device must keep working without the screen.

- Vertical bars: one for the whole mix, one per channel.
- Joystick left/right selects a bar, up/down changes its volume.
- Icon legends for the four keys down the left edge, level with the keys.
- The top key (power icon) switches the selected bar off and on, keeping its volume.
- The second key (notes icon) shows the [samples](#sample-library-and-selection) page.
- The display turns off after `LIGHT_TIMEOUT_S` without a press.
- With the display off, a press only turns it on, showing the volumes page.
- The third key (animation icon) shows the [animation](#animation) page. It does nothing if that page is already shown.
- The fourth key (bars icon) shows the volumes page. It does nothing if that page is already shown.
- Volumes and on/off switches (not the master's) MUST both be saved, as in [Volume persistence](#volume-persistence).

## Animation

Changes the sound only. The set and saved volumes do not change.

- **Wobble:** every channel, stingers too, swells and sinks around its volume by up to the set number of volume levels, following a sine wave. `WOBBLE CYCLE SEC` is the time of one cycle (one swell and one sink). The channels run at different speeds against it, by different prime percentages, one per channel in the order of the channels, so they never fall into step.
- **Fade:** sets how many volume levels the `MASTER VOLUME` drops by, never up. Playback starts at the set volume, drops gradually, and after the set minutes stays at the set level minus that drop. A drop above the set volume ends silent before the set minutes.
- **Actual volume:** every bar shows, as a bar two pixels wide touching its side, on the same track, the level playing now. It has the bar's colour, and pale green while an animation moves it: the wobble for a channel, the fade for `MASTER VOLUME`. It is 0 while the bar is off. It never touches the column's frame.
- **Restart:** wobble and fade start over at power-on and when `MASTER VOLUME` is switched off and on again. Their four faders and switches are saved like the volumes.
- **Page:** four faders with the layout and controls of the volumes. The two faders of an effect (`WOBBLE VOLUME` and `WOBBLE CYCLE SEC`, `FADE DELTA LEVEL` and `FADE IN MINUTES`) switch on and off together, and the effect runs while `WOBBLE VOLUME` or `FADE DELTA LEVEL` is on. All four start on.

Defaults and limits: [tuning.h](../src/tuning.h).

## Sample library and selection

- Firmware and samples are flashed separately. Flashing either leaves the saved settings alone.
- The samples sit in fixed flash slots, one per sample: loop slots and shorter stinger slots. Layout: [CMakeLists.txt](../CMakeLists.txt).
- A VS Code task flashes only the samples that changed.
- Sample preparation cuts every sample to fit its slot (`LOOP_MAX_S`, `STINGER_MAX_S`).
- A samples page, on the second key, has one list for the rain and one for the stinger, with a short name per sample.
- The highlighted sample plays as the joystick moves over it, alone: the other channels are silent until the page is left.
- The top key, shown as a tick on this page, confirms the highlighted sample. The choice is saved.

## Decisions

### Codec: QOA

QOA fits more audio than ADPCM at about the same noise, while staying simple and light. Flash per minute is for mono audio. The share of one core is an unbenchmarked estimate.

| Codec | Flash per minute | Share of one core | Trade-off |
| --- | --- | --- | --- |
| IMA ADPCM, 22.05 kHz | 662 kB | about 1% | Trivial, some added noise |
| **QOA, 22.05 kHz (picked)** | 535 kB | a few % | Single small file, less flash than ADPCM |
| MP3, 64 kbps | 480 kB | 15–30% | Harder to loop without a gap |
| Opus, 48 kbps | 360 kB | 20–50% | Most work to integrate, more RAM |

**Storage: flash, no microSD.** A few minutes of audio fit in flash with no extra hardware. A microSD module over SPI (for example on GP4–GP7) could hold hours of audio, but needs extra wiring and room in the case.
