# piconoise

A bedside noise generator for tinnitus. Built from a Raspberry Pi Pico 2 and Waveshare boards.

![The Pico boards with the screen on, between the two loudspeakers](docs/testbed-prototype.webp)

The testbed prototype, in a temporary cardboard case.

## Use

It starts playing as soon as the device is powered.

With the screen, held with the four keys on the left:

<img src="docs/screen.png" alt="The screen: key icons on the left, then a volume bar for the whole mix and one each for brown noise, rain and thunder" width="240"> <img src="docs/screen-animation.png" alt="The animation page: four bars for the wobble and the fade" width="240">

| Control | Action |
| --- | --- |
| Joystick left / right | Select the whole mix (`MASTER VOLUME`) or a channel |
| Joystick up / down | Change its volume (hold to repeat) |
| Top key (power icon) | Switch it off or on |
| Second key (notes icon) | Show the samples page |
| Third key (waves icon) | Show the animation page |
| Fourth key (bars icon) | Show the volumes page |

The display turns off when idle. Press any key or the joystick to wake it, on the volumes page.

### Samples

Pick the rain and the thunder sound. Left / right selects the list, up / down plays a sample on its own, and the top key (tick icon) keeps it. The chosen one is filled green. Leaving the page brings the mix back.

### Animation

Slow changes of the sound; your volumes stay as set. Same controls, except that the power key switches `WOBBLE VOLUME` with `WOBBLE CYCLE SEC`, and `FADE DELTA LEVEL` with `FADE IN MINUTES`, together.

| Bar | Sets |
| --- | --- |
| `WOBBLE VOLUME` | How many volume levels each channel swells and sinks |
| `WOBBLE CYCLE SEC` | Seconds of one cycle |
| `FADE DELTA LEVEL` | How many volume levels the mix drops by at the end |
| `FADE IN MINUTES` | Minutes to get there, from your set volume at switch-on |

Beside each bar, a thin line shows the volume playing now.

These settings are saved. Wobble and fade start over when you power the device, or switch `MASTER VOLUME` off and on.

## Status

Work in progress, see the [plan](docs/plan.md).

- Brown noise, a rain loop and random thunder, mixed.
- A volume and an on/off switch for the whole mix and for each channel.
- Animation: a wobble of the channels and a fade after switching on.
- A choice of rain loops and thunder samples, flashed apart from the firmware.
- Settings remembered across power cycles.
- Optional screen and joystick, with automatic display off.

## Supported hardware

- Raspberry Pi Pico 2
- Waveshare Pico-Audio (original version) with its two loudspeakers
- Waveshare Pico-LCD-1.3 (optional)

Parts and wiring: [docs/hardware.md](docs/hardware.md).

## Build

Requires the [Raspberry Pi Pico SDK](https://www.raspberrypi.com/documentation/microcontrollers/c_sdk.html) and CMake.

1. Open the folder in VS Code with the Raspberry Pi Pico extension and build, or run CMake with `PICO_SDK_PATH` set.
2. For a new Pico, hold BOOTSEL while plugging it into USB and copy `build/piconoise.uf2` to the drive that appears.
3. Run the VS Code task "Flash Samples" (or `picotool load -u -f build/library.elf`).

Later, flash code changes with "Run Project" and sample changes with "Flash Samples".

To change or add sounds, see [sounds/README.md](sounds/README.md). Default volumes are in [tuning.h](src/tuning.h).
