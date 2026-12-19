# Original sounds

- `loops/`: sounds that play continuously. They get a crossfade at the seam.
- `stingers/`: short sounds that play now and then, like thunder. No crossfade.

This is a collection: it can hold more files than the firmware uses, to compare alternatives. Only a few are selected for the firmware, in `CMakeLists.txt`. Never delete an original.

Each file needs a row below with its license and the source page that proves it.

- The license must allow redistribution and modification: the sounds are resampled, crossfaded and flashed to the device, so NoDerivatives licenses are out.
- Licenses that require attribution (CC-BY) are listed with the author and must be credited in the project.
- Every original is changed before it is flashed (cut, mono, resampled, gain, QOA encoding): see the [pipeline](../README.md#pipeline).

`Start (s)` is where the sound begins, in seconds: everything before it is cut. The originals stay whole. `sounds/qoa/make-qoa.sh` reads this column, and still cuts what is longer than the loop or stinger maximum, counting from the start.

| Short name | File | Start (s) | Source URL | Author | License |
| --- | --- | --- | --- | --- | --- |
| `WINDOW` | `loops/483114__karinalarasart__by-the-window-rain.wav` | 0 | https://freesound.org/people/karinalarasart/sounds/483114/ | karinalarasart | [CC0 1.0](http://creativecommons.org/publicdomain/zero/1.0/) |
| `GENTLE` | `loops/553390__legnalegna55__rain-sound-effect-gentle-rain-on-window.mp3` | 3 | https://freesound.org/people/Legnalegna55/sounds/553390/ | Legnalegna55 | [CC0 1.0](http://creativecommons.org/publicdomain/zero/1.0/) |
| `LEAVES` | `loops/671244__damascus8__rain-on-leaves.m4a` | 0 | https://freesound.org/people/Damascus8/sounds/671244/ | Damascus8 | [CC0 1.0](http://creativecommons.org/publicdomain/zero/1.0/) |
| `RUMBLE` | `stingers/744723__emulius__thunder-08.wav` | 0 | https://freesound.org/people/Emulius/sounds/744723/ | Emulius | [CC0 1.0](http://creativecommons.org/publicdomain/zero/1.0/) |
| `TWIN` | `stingers/868706__harrypanot_production__rich-sound-of-thunder.wav` | 0 | https://freesound.org/people/HarrypaNot_Production/sounds/868706/ | HarrypaNot_Production | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) |
