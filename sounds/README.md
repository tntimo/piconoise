# Sounds

- `original/`: the collection of source recordings, in `loops/` and `stingers/`, and the one table of their licenses. Never deleted: only a few are used by the firmware.
- `qoa/`: the conversion script [make-qoa.sh](qoa/make-qoa.sh) and the files it writes, in `loops/` and `stingers/` like `original/`. Each output keeps the name of its original, which links it to its license row. The firmware uses the ones named in `CMakeLists.txt`. Each sound gets two files:
  - `<name>.qoa`: the firmware audio.
  - `<name>.info`: what the firmware build needs, see below. A sound is not used without it.
- `processing/`: [loudness.py](processing/loudness.py), the ISO 532-1 loudness model that computes `match_db`, and the code that renders the firmware's brown noise for it.
- `noise.info`: `rate_hz` and `match_db` of the generated brown noise, which has no sample file.

## Pipeline

`sounds/qoa/make-qoa.sh` converts every original (WAV, FLAC, MP3 or M4A). Everything runs in float, so there is one rounding to 16 bits, with dither. Per sound:

1. Mono, at `RATE`, with the soxr resampler. The seconds before the sound's `Start (s)` in [original/README.md](original/README.md) are cut.
2. Loops: cut to `LOOP_MAX_S` at most, then the start is crossfaded into the end, so the last sample flows into the first when playback wraps around. Stingers: cut to `STINGER_MAX_S` at most, with a fade-out.
3. Gain so the true peak is -3 dBFS. The sources are quiet, so this is done before encoding, not in the firmware.
4. Optional pre-emphasis (`PREEMPHASIS`), then the 16-bit rounding.
5. QOA encode.
6. Measure, and write `<name>.info`.

At the end each sound is measured against the brown noise to get its `match_db`. The noise is always the reference, so adding a sound never changes the others.

Why these steps: [docs/theory.md](../docs/theory.md) and the requirements in [docs/requirements.md](../docs/requirements.md#milestone-2-audio-samples).

## The .info files

| Field | Meaning | Used by |
| --- | --- | --- |
| `rate_hz` | Sample rate. The firmware plays at this rate. | CMake |
| `preemphasis` | Pre-emphasis the file was encoded with; the firmware undoes it. 0 is off. | CMake |
| `match_db` | Base gain, at most 0 dB, that makes the sound as loud to the ear as the brown noise (ISO 532-1). | CMake |
| `gain_applied_db` | Gain applied before encoding. | Reference |
| `integrated_lufs`, `max_short_term_lufs`, `max_momentary_lufs`, `loudness_range_lu`, `true_peak_dbfs` | EBU R128 measurements of the sound as played. | Reference |

A sample is a loop or a stinger by its folder under `qoa/`. The `.info` files are generated: do not edit them.

## The sample library

The samples live in fixed flash slots, apart from the firmware. `add_sound(NAME file)` in `CMakeLists.txt` puts a sample in the next slot of its kind, with the used `.info` fields. `NAME` is what the screen shows. The build writes `build/library.elf`.

To add or change a sound:

1. Add or edit its `add_sound` line. Add new ones after the others of their kind: the saved choice is the slot number.
2. Run the VS Code task "Flash Samples". It writes only the flash sectors that changed.

## Running it

The script needs ffmpeg (with libsoxr), gcc, g++ and python3 with venv. It builds the encoder from [third_party/qoa/](../third_party/qoa/README.md) and installs the loudness model into `build/venv`. With MSYS2: `pacman -S mingw-w64-ucrt-x86_64-ffmpeg mingw-w64-ucrt-x86_64-gcc python`.

Run `sounds/qoa/make-qoa.sh` to convert everything. Options (environment variables): `RATE` (default 22050, the rate the firmware plays at) and `PREEMPHASIS` (default 0, off).
