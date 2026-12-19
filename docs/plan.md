# Plan

Each milestone is specified in [requirements.md](requirements.md).

## Current status

Milestone 2 is built and heard on the device (levels still being tuned by ear). Milestone 3 runs on the device:

- Brown noise, a rain loop and random thunder are mixed and sent to the Pico-Audio board over I2S (PIO, pins in [hardware.md](hardware.md#pins-and-breadboard-wiring)). The output rate is the samples' rate, so nothing is resampled. The I2S slots are wide enough to keep the bit clock inside the DAC's range (see [i2s.pio](../src/i2s.pio)).
- The samples are QOA files decoded one frame at a time, from the [sample library](requirements.md#sample-library-and-selection) in flash, chosen on the samples page. Tried on the device. Their rate, pre-emphasis and level come from the `.info` files (CMake reads them).
- Sample prep normalizes in float before encoding. The sources (both samples and the noise) are leveled by ISO 532-1 perceived loudness, not peak. Background: [theory.md](theory.md).
- DMA plays a ring buffer, so decoding and the BOOTSEL read do not interrupt the audio.
- Volume is a set of levels plus mute, evenly spaced in dB. The whole mix and each channel have a level and an on/off switch. Range tuned against the [volume reference](hardware.md#volume-reference).
- The optional [screen](hardware.md#screen) and its controls work as in [milestone 3](requirements.md#milestone-3-display-and-input). It is drawn without a framebuffer, one bar at a time, between audio blocks.
- [Animation](requirements.md#animation), set on its own page.
- Values and on/off switches are saved to flash ([volume persistence](requirements.md#volume-persistence)). A record holds every fader, the animation's too.
- The BOOTSEL button cycles test modes: all on, the samples alone (noise off, to compare their levels), then all off. Playback starts on power-up, as last set.
- Everything tuned by ear is in `tuning.h`, including the channels of the mix: lists of generators, loops and stingers, each with its own default level, and stingers with their own min and max gap.
- Code is in `src/`, split by job:
  - `pinoise.cpp`: main, builds the sources, the watchdog loop.
  - `mixer.h`, `mixer.cpp`: faders, generator and sample sources, the mix. `channels.h`: the types of the channel lists.
  - `i2s_out.*`: PIO, DMA and the ring.
  - `controls.*`: joystick, keys, BOOTSEL test modes (`bootsel.cpp`).
  - `screen.*`: bars and legends. `lcd.*`, `font.h`, `icons.h`: display driver and bitmaps.
  - `settings.*`: saved settings.
  - `sample.h` (QOA playback), `noise.cpp`, `gain.h`, `sounds.h` (the library slots), `qoa_impl.c` (QOA decoder, built as C).
  - Sound preparation: `sounds/qoa/make-qoa.sh` and `sounds/processing/` (see [sounds/README.md](../sounds/README.md)).
- The hardware watchdog is on, fed once per mixed block, which needs the audio ring to drain, so a hang or stalled DMA/PIO reboots. Output correctness and other tasks are not checked yet.
- USB stdio is on, so `picotool load -f` reflashes without holding BOOTSEL.

Milestone 1 is done. Not done: gray noise.

| Milestone | Scope |
| --- | --- |
| 1 (done) | Brown noise, on/off button, constant volume, watchdog |
| 2 (on the device, tuning levels) | QOA audio samples (rain, thunder) mixed with the noise |
| 3 (on the device) | Display and input controls, saved volume |

## Sounds

[sounds/](../sounds/README.md) holds the originals and the script that converts them to QOA. Each original becomes a QOA file with the same name; a loop is cut to its maximum length. The firmware uses the files named in `CMakeLists.txt`. The rain `483114` (`WINDOW`) sounded like pure noise through QOA: it is in the library to compare, not the default.

## Later

- Equalizer: the brown noise is not adjustable. Add an EQ-like setting to shape its spectrum, as myNoise does.
- Speaker response in the loudness match: `sounds/processing/loudness.py` assumes a full-range speaker and an assumed playback level, which misjudges the small loudspeakers. Measure the speaker (a sweep recorded with a phone) and model it.

## Documents

- [requirements.md](requirements.md): what the device must do, milestones, decisions, open questions.
- [hardware.md](hardware.md): parts, pins, the screen and the volume reference.
- [theory.md](theory.md): audio theory behind the rate, codec, loudness and looping choices, with a nomenclature.
- [research_notes/](research_notes/): source notes from research.
