# Theory

The audio facts behind piconoise: rate, bit depth, codec, loudness, looping. Only what applies to this device: mono, 22.05 kHz, QOA from flash, a small speaker, quiet bedtime levels.

Figures about "the rain" were measured on the first 20 s of `483114__karinalarasart__by-the-window-rain.wav`, mixed to mono, resampled to 22.05 kHz with scipy and encoded with `qoaconv` with plain rounding.
## Nomenclature

| Term | Meaning |
| --- | --- |
| Band SNR | SNR inside one frequency band. Shows where noise hurts. |
| Bed | The steady sources: noise and rain loop. |
| Crest factor | Peak minus RMS, in dB. Rain is about 22 dB (measured). |
| dB SPL | Sound pressure level in air. |
| dB(A) | dB SPL weighted by the ear's sensitivity at low levels. |
| dBFS | Level relative to digital full scale. A full-scale sine is -3.01 dBFS RMS. |
| Equal-power fade | Crossfade whose two gains keep the total power constant (-3 dB each at the midpoint). ffmpeg's `qsin`. |
| Float | Floating-point numbers: no rounding to 16 bits yet. |
| IMA ADPCM | A 4-bit adaptive codec. Simpler than QOA. |
| ISO 532-1 | Zwicker loudness model. What `loudness.py` uses for level matching. |
| K-weighting | The BS.1770 filter (bass cut, treble shelf). Made for speech and music. |
| LMS | Least mean squares: the adaptive predictor in QOA. |
| LSB | One step of the 16-bit scale, 2/65536 = 3.05e-5 of full scale. |
| LUFS | Loudness units relative to full scale: K-weighted level, ITU-R BS.1770. |
| Masking | A sound hiding another sound close to it in frequency and time. |
| Normalize | Apply gain so the peak reaches a chosen level. |
| Nyquist | Half the sample rate. The highest frequency the samples can hold: 11.025 kHz here. |
| Peak | Largest absolute sample. |
| Phon | Loudness level: the dB SPL of a 1 kHz tone that sounds equally loud. |
| Pre-emphasis | Boosting the highs before encoding and cutting them after decoding. Moves flat codec noise away from the weak highs. |
| QOA | Quite OK Audio: the fixed-rate codec used for the samples. |
| Residual | What is left after the QOA predictor: the part that gets coded. |
| RMS | Root mean square: the average power as a level. |
| Scale factor | Per-slice step size of the QOA quantizer. |
| Seam | The join where a loop's end meets its start. |
| Slice | QOA unit: 20 samples in 64 bits. |
| SNR | Signal power over noise power, in dB. Higher is cleaner. |
| Stinger | A rare one-shot sound on top of the bed: the thunder. |
| White, pink, brown noise | Spectral slope of 0, -3 and -6 dB per octave. Brown has almost all its energy under 200 Hz. |
| µ-law | An 8-bit codec whose steps grow with the level, so its noise follows the signal. |

## Sample rate and bandwidth

At 22.05 kHz the Nyquist frequency is 11.025 kHz.

- Resampling to 22.05 kHz uses a lowpass filter. soxr's default keeps the bandwidth up to 0.913 of Nyquist (10.07 kHz) and starts blocking at Nyquist (11.025 kHz) ([soxr.h](https://raw.githubusercontent.com/chirlu/soxr/master/src/soxr.h)).
- Energy of the rain source by band, relative to the band below 2 kHz: 0 dB there, 2-5 kHz -15.9, 5-8 kHz -22.1, 8-11 kHz -23.8, 11-16 kHz -27.6, above 16 kHz -32.0. Cutting at 11 kHz drops about 1/400 of the energy.
- A 32 kHz rate (Nyquist 16 kHz) is an option in `make-qoa.sh` (`RATE=32000`).

## Bit depth and level before encoding

Rounding to 16 bits adds a little noise, spread evenly over all frequencies. With one step Δ = 3.05e-5 of full scale, its power is Δ²/12, which is -101.1 dBFS RMS ([Wikipedia, Quantization](https://en.wikipedia.org/wiki/Quantization_(signal_processing)); 10 log10(Δ²/12) in dB). The level is fixed, whatever the signal. A quiet file therefore ends up with a worse SNR than a loud one.

Rain peaking at -15.6 dBFS with -38 dBFS RMS (about 412 LSB):

- SNR after rounding as it is: 101.1 - 38.0 = 63.1 dB.
- If the file is first made louder in float, so its peak is -3 dBFS (+12.6 dB), the SNR is 63.1 + 12.6 = 75.7 dB.
- QOA's own noise (about -65 dBFS, see below) is 36 dB above the rounding noise at the original level, and rises with any gain, so normalizing does not help against it.
- The rain encoded quiet and normalized differed by +0.7 dB SNR.

## QOA

### Format

From [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h):

- Slice: 20 samples in 64 bits = a 4-bit scale-factor index + twenty 3-bit residual codes.
- Frame: 8-byte header + 16-byte LMS state per channel + 256 slices = 5120 samples per channel.
- Predictor: a 4-tap adaptive filter (sign-sign LMS) that guesses the next sample from the last four decoded ones.
- Scale factors: 16 values, `round((s+1)^2.75)` for s = 0..15, from 1 up to 2048.
- Residual levels per slice: ±0.75, ±2.5, ±4.5, ±7 times the scale factor. Eight levels only.
- The encoder tries all 16 scale factors per slice and keeps the one with the lowest squared error. No noise shaping.

### Size at 22.05 kHz mono

- One frame is 2072 bytes for 5120 samples, so 3.2375 bits per sample. At 22050 samples/s that is 8.92 kB/s, which matches the measured 8925 B/s.
- That is 535 kB per minute.
- The 3 MiB audio ceiling (3,145,728 B) holds about 352 s of audio at this rate.
- At 32 kHz it is 777 kB per minute, 1.45× more (sizes of the encoded rain).

### Noise

QOA noise follows the signal level: the scale factor tracks the residual. So the SNR stays flat from about -15 to -35 dBFS RMS. The white, pink and brown rows come from a simulation on synthetic signals, the rain row from a measurement. No published measurement of QOA noise was found.

| Signal | SNR |
| --- | --- |
| White noise | about 15 dB |
| Pink noise | about 20 dB |
| Brown noise | about 33 dB |
| Real rain, 22.05 kHz | 27 dB |

The noise spectrum is flat, the rain's is not. Band SNR of the real rain at 22.05 kHz, normalized to -1 dBFS peak:

| Band | SNR |
| --- | --- |
| 0-0.5 kHz | 40.0 dB |
| 0.5-2 kHz | 26.3 dB |
| 2-5 kHz | 16.8 dB |
| 5-8 kHz | 10.7 dB |
| 8-11 kHz | 8.4 dB |

The largest codable residual is 7 × 2048 = 14336, which is -7.2 dBFS (largest scale factor 2048 × largest level 7). A residual above it is clamped.

### Pre-emphasis

Encoding `x[n] - a·x[n-1]` and undoing it after decoding moves noise out of the highs. Same file size.

| a | 5-8 kHz | 8-11 kHz | 0-0.5 kHz | Overall |
| --- | --- | --- | --- | --- |
| 0 | 10.7 dB | 8.4 dB | 40.0 dB | 27.1 dB |
| 0.5 | 12.6 dB | 12.0 dB | 34.3 dB | 26.1 dB |
| 0.7 | 13.4 dB | 13.1 dB | 29.8 dB | 24.3 dB |
| 0.9 | 14.1 dB | 14.1 dB | 21.6 dB | 20.1 dB |

With a = 0.5 the SNR above 5 kHz rises by 2 to 4 dB. The SNR below 0.5 kHz falls by 5.7 dB and the overall SNR by 1 dB.

### Alternatives

SNR against the 16-bit original at the same rate, for the normalized rain. The IMA ADPCM, µ-law and 12-bit rows come from small numpy implementations written for the comparison.

| Codec at 22.05 kHz | SNR | Flash per minute |
| --- | --- | --- |
| QOA (3.24 bit) | 27.1 dB | 535 kB |
| IMA ADPCM (4 bit) | 27.6 dB | about 662 kB |
| 8-bit µ-law | 37.7 dB | 1.32 MB |
| 12-bit linear | 54.9 dB | about 1.98 MB |

## Loudness and level matching

### Hearing and low volume

Equal-loudness contours depend on level. dB SPL needed to sound as loud as a 1 kHz tone at the same phon (computed from the parameters in Table 1 of [ISO 226:2003](https://cdn.standards.iteh.ai/samples/34222/d93363dbdafa470aab734f04d091065b/ISO-226-2003.pdf); the formula was checked only at 1 kHz, where it returns 40.0 dB):

| Loudness | 63 Hz | 125 Hz | 250 Hz | 1 kHz | 4 kHz |
| --- | --- | --- | --- | --- | --- |
| 20 phon | 58.6 | 43.9 | 32.0 | 20.0 | 15.1 |
| 40 phon | 73.1 | 60.6 | 50.4 | 40.0 | 36.6 |
| 60 phon | 85.9 | 75.6 | 67.5 | 60.0 | 57.6 |
| 80 phon | 98.4 | 90.1 | 84.3 | 80.0 | 78.3 |

- At 63 Hz the extra dB SPL over 1 kHz is 38.6 dB at 20 phon and 18.4 dB at 80 phon.

### Which metric for which source

- **Peak:** EBU R 128 says peak normalisation has led to considerable loudness differences between programmes, so programme loudness is used instead ([EBU R 128](https://tech.ebu.ch/docs/r/r128.pdf)).
- **LUFS:** it is K-weighted. In a listening test the 63 Hz octave band needed 9.975 dB of gain to match 1 kHz, where BS.1770 predicted 2.73 dB ([Fenton and Lee, AES 143](https://eprints.hud.ac.uk/33794/1/AES%20143_AlternativeFilters_FentonLee4_Final.pdf)).
- **ISO 532-1:** it is what `loudness.py` uses. It needs the playback level, which is assumed, not measured.
- **Short content:** EBU uses the maximum short-term loudness (3 s window) for short-form content ([Tech 3343](https://tech.ebu.ch/docs/tech/tech3343.pdf)).
- **Integrated loudness:** it ignores blocks more than 10 LU below the average ([BS.1770-5](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)).

## Looping

- The right fade shape depends on how alike the two overlapping stretches are. Call that r: 0 for unrelated sounds, 1 for identical ones. To keep the total power constant, each of the two gains at the midpoint must be 1/√(2 + 2r) ([Fink, Holters and Zölzer, DAFx-16](https://www.hsu-hh.de/ant/wp-content/uploads/sites/699/2017/10/Fink-Holters-Zölzer-2016-Signal-matched-power-complementary-cross-fading-and-dry-wet-mixing.pdf), eq. 11).

| Material | r | Fade shape | Gain of each side at the midpoint |
| --- | --- | --- | --- |
| Different stretches of noise | about 0 | Equal power | 0.707 (-3 dB) |
| The same samples | 1 | Linear | 0.5 (-6 dB) |

