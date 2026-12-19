# Offline audio-asset pipeline and codec alternatives for piconoise (RP2350, QOA rain/thunder)

Method note: official docs were fetched where reachable. The ffmpeg-filters page is 592 KB and the fetch tool truncates it, so the `ebur128` section (20.10) could not be read from the official page. Items marked UNVERIFIED come from memory or secondary sources. Items marked MEASURED come from experiments I ran on the repo's actual source files (scripts: `exp.py`, `exp2.py`, `exp3.py` in the session scratchpad; ffmpeg and gcc are not on PATH in this environment, so scipy `resample_poly` stood in for ffmpeg's resampler and the existing `build/qoa-tools/qoaconv` ELF was run via WSL). The repo's own sample quality numbers therefore approximate, but are not identical to, the make-qoa.sh output.

## Repo facts (read from the repo)

- `sounds/qoa/make-qoa.sh`: ffmpeg `-ac 1 -ar 22050 -c:a pcm_s16le`, `acrossfade` 2 s seam (qsin), `qoaconv`, then `ebur128=peak=true` summary parsed into `<name>.loudness` (integrated LUFS, LRA, true peak). No gain stage, no dither option, default resampler (swr), no soxr.
- Rain source `sounds/original/loops/483114__...rain.wav`: 96 kHz, stereo, 16-bit (WAV header: 0x17700 Hz, 2 ch, 16 bit), 68.5 s. Current `.loudness`: -38.3 LUFS, LRA 1.5, true peak -15.6 dBFS. Current `.qoa` is 593,272 B.
- Thunder source `stingers/744723__emulius__thunder-08.wav`: 48 kHz, stereo, 24-bit, about 19 s. Current `.qoa` 169,432 B.

## 1. Pipeline changes: normalization, gain staging, resampling

### Takeaway
Normalize in float, once, as the last step before the single 16-bit rounding (resample, mix to mono, gain, dither, quantize), using a fixed peak target such as -1 dBFS true peak. Use a plain linear gain (`volume=...dB:precision=float`), not default-mode `loudnorm`. Record the gain applied and re-measure LUFS/RMS/peak after normalization. MEASURED: normalization barely changes QOA's SNR (about +0.7 dB) because QOA noise tracks the signal level. Its real value is headroom and a sane baseline for the mixer, not codec quality.

### Cited Findings
- `volume` filter: `precision` accepts `fixed` (8-bit fixed point, only U8/S16/S32), `float` (32-bit float, the default) and `double`. `replaygain` default `drop`. — [ffmpeg-filters, 8.120 volume](https://ffmpeg.org/ffmpeg-filters.html)
- `loudnorm` linear mode: option `linear` "normalize by linearly scaling the source audio"; needs `measured_I`, `measured_LRA`, `measured_TP`, `measured_thresh` (and optionally `offset`). It falls back to dynamic mode if the target LRA is below the source LRA or the gain would push true peak above the target. — [ffmpeg-filters, 8.97 loudnorm](https://ffmpeg.org/ffmpeg-filters.html)
- `loudnorm` `print_format=summary|json|none` (default none) prints the measurements needed for pass two. `offset` gain "is applied before the true-peak limiter". `dual_mono=true` treats a mono file as dual-mono so the R128 measurement is corrected for stereo playback (default false). — [ffmpeg-filters, 8.97](https://ffmpeg.org/ffmpeg-filters.html)
- `loudnorm` dynamic mode: "to accurately detect true peaks, the audio stream will be upsampled to 192 kHz"; the docs advise setting an explicit output rate with `-ar` or `aresample`. — [ffmpeg-filters, 8.97](https://ffmpeg.org/ffmpeg-filters.html)
- `alimiter` options: `limit` (default 1), `attack` (5 ms), `release` (50 ms), `asc`, `level` (auto level output, default enabled), `latency`, `level_in`/`level_out`. — [ffmpeg-filters, 8.31 alimiter](https://ffmpeg.org/ffmpeg-filters.html)
- `astats` reports `Peak_level` and `RMS_level` in dBFS, plus windowed `RMS_peak`/`RMS_trough` (`length` sets the window). — [ffmpeg-filters, 8.59 astats](https://ffmpeg.org/ffmpeg-filters.html)
- `aresample` with soxr: `resampler=soxr` (default swr); `precision` (soxr only, default 20 bits, 28 gives SoX "Very High Quality"); `cutoff` (0 to 1, default 0.97 swr, 0.91 soxr); `dither_method` default 0 (none), values `rectangular`, `triangular`, `triangular_hp`, `lipshitz`, `shibata`, `low_shibata`, `high_shibata`, `f_weighted`, `modified_e_weighted`, `improved_e_weighted`; `dither_scale` default 1. For soxr, `filter_size`, `phase_shift`, `exact_rational`, `filter_type`, `kaiser_beta` do not apply. — [ffmpeg-resampler](https://ffmpeg.org/ffmpeg-resampler.html)
- `ebur128` peak modes are `none`, `sample`, `true`. True-peak mode needs libswresample. The summary prints a separate "Sample" or "True" peak block in dBFS. Derived from the FFmpeg doxygen of `f_ebur128.c`, not from the user doc page (UNVERIFIED against the filters page). — [f_ebur128.c (7.0)](https://ffmpeg.org/doxygen/7.0/f__ebur128_8c_source.html)
- RP2350: dual Cortex-M33 at 150 MHz, 520 KB SRAM, hardware single-precision FPU, DSP instructions; Pico 2 has 4 MB flash. — [Raspberry Pi RP2350 product page](https://www.raspberrypi.com/products/rp2350/)
- MEASURED on the rain source (first 20 s, mono mix, resampled to 22.05 kHz): quiet version has peak -15.9 dBFS, RMS -37.0 dBFS; gain needed for -1 dBFS sample peak is +14.9 dB, giving RMS -22.1 dBFS. QOA SNR: 26.4 dB quiet vs 27.1 dB normalized (nearest-rounding), 27.0 dB with triangular dither. Dither made no measurable difference to QOA SNR.
- MEASURED spectrum of the rain source: energy relative to total is 0 dB below 2 kHz, -15.9 dB at 2-5 kHz, -22.1 dB at 5-8 kHz, -23.8 dB at 8-11 kHz, -27.6 dB at 11-16 kHz, -32.0 dB above 16 kHz. So the 22.05 kHz Nyquist throws away only about 1/500 of the energy (above 11 kHz is at least 27 dB down), but the content between 5 and 11 kHz is 22-24 dB under the low-frequency bulk.
- MEASURED QOA noise is roughly spectrally flat while the signal is not, so band SNR (22.05 kHz, normalized): 0-0.5 kHz 40.0 dB; 0.5-2 kHz 26.3; 2-5 kHz 16.8; 5-8 kHz 10.7; 8-11 kHz 8.4 dB. The hiss/"sparkle" of the rain is coded with only about 8-11 dB SNR.
- MEASURED first-order pre-emphasis experiment (encode `x[n] - a*x[n-1]`, normalized to -1 dBFS, de-emphasize `1/(1 - a z^-1)` after decode, same file size): a=0 band SNR [40.0, 26.3, 16.8, 10.7, 8.4] dB (overall 27.1); a=0.5 [34.3, 21.7, 15.3, 12.6, 12.0] (overall 26.1); a=0.7 [29.8, 18.8, 15.2, 13.4, 13.1] (24.3); a=0.9 [21.6, 16.0, 15.8, 14.1, 14.1] (20.1). Pre-emphasis moves QOA noise out of the HF band at the cost of LF SNR; a=0.5 gains about 4 dB at 5-11 kHz. Whether this sounds better is untested (no listening).

### Recommended ffmpeg recipe (UNVERIFIED on this machine, ffmpeg not installed here; options are from the docs cited above)
- Pass 1, measure source in float, no output: `ffmpeg -i in.wav -af "aresample=22050:resampler=soxr:precision=28:cutoff=0.95,pan=mono|c0=0.5*c0+0.5*c1,astats=measure_overall=Peak_level+RMS_level:measure_perchannel=none,ebur128=peak=true" -f null -`. Parse sample peak (use `astats` Peak_level or ebur128 sample-peak mode) and compute `gain_dB = target_peak_dBFS - peak_dBFS` in the shell.
- Pass 2, apply gain in float and quantize once with dither: `-af "aresample=22050:resampler=soxr:precision=28,pan=mono|c0=0.5*c0+0.5*c1,volume=${gain_dB}dB:precision=float,aresample=osf=s16:dither_method=triangular"` (or `-sample_fmt s16` with `-dither_method`). Order matters: all float, one rounding at the end.
- Target: peak, not loudness, as the normalization criterion. The mono pan averages two channels, so channel-correlated content is unchanged and uncorrelated noise drops 3 dB; measure peak after the mono mix, not on the stereo source.
- Why not `loudnorm`: default is dynamic mode, which applies time-varying gain, alters dynamics, and upsamples to 192 kHz; for steady rain it also flattens the natural swell. Linear mode needs two passes and silently falls back to dynamic mode if the true-peak target would be exceeded. For a quiet source (-38 LUFS) a loudness target such as -23 LUFS is unreachable under a -1 dBTP ceiling without limiting or fallback, so a pure peak target is simpler. Use `loudnorm` only for measuring (`print_format=json`) if a LUFS number is wanted.
- Why not `alimiter`/`dynaudnorm`: both change dynamics; unnecessary because a pure gain suffices when the peak ceiling is the constraint. `dynaudnorm` is not documented in the pages I read (not verified).
- Seam: run the crossfade before the gain stage (or keep it before the final peak measure) so the normalized peak is measured on what is actually encoded. Crossfading before normalization keeps the gain value correct for the final loop.
- True peak vs sample peak: QOA is lossy, so decoded peaks can overshoot the source peak by a fraction of a dB; leave 1 dB (or more, about -1.5) of headroom and check the decoded file's peak rather than trust the source peak. The decoder in firmware should saturate on output.

### Inferences
- The quiet source is a 16-bit file occupying about 13.4 bits (peak -15.9 dBFS). Rounding it to 16 bits at the quiet level adds a noise floor at about -98 dBFS, against signal RMS of -37 dBFS, i.e. about 61 dB SNR from rounding alone. That is well below QOA's roughly 26 dB, so level-related 16-bit rounding is not the bottleneck; normalization before encode gives little codec benefit.
- Benefit of normalizing before encoding is operational: firmware gain can always be less than or equal to 1 (attenuation only, no digital gain above unity), the full 16-bit I2S range is used at maximum volume, and no firmware headroom math is needed. Normalizing after decoding with gain greater than 1 would also work (QOA noise scales with gain), but wastes DAC range at low volume settings.
- Because QOA's noise is flat and the rain's hiss sits 22-24 dB below its LF bulk, the audible artifact is probably HF noise (a "grainy" hiss), not the sample rate. A high-pass filter around 60-100 Hz before encoding (the LF band consumes the QOA predictor budget and carries no useful rain content) and/or light pre-emphasis with matching de-emphasis in firmware could help more than raising the sample rate. Both untested by ear.

### Gaps
- Official `ebur128` option text (peak modes, `dualmono`, `framelog`, `target`) could not be read; the page exceeded the fetch limit.
- No listening tests were possible; no ffmpeg or gcc on this machine's PATH, so the exact pipeline of make-qoa.sh could not be reproduced.
- Thunder LUFS/peak after normalization not measured.

## 2. Measuring encode quality objectively; experiment design

### Takeaway
Round-trip the exact file that was encoded: WAV (16-bit mono at the target rate) to `qoaconv` to `.qoa`, then `qoaconv` back to WAV, and compare in float with numpy (overall SNR plus per-band SNR). ffmpeg alone can do overall SNR with `asdr` but cannot do per-band analysis without extra filters; numpy/scipy is easiest. Always include a listening A/B at matched loudness.

### Cited Findings
- `qoaconv` prints the PSNR (and bit rate) for each conversion, e.g. "psnr: 68.12 db" for the 44.1 kHz encode and "bit rate" of the file; QOA decode from `.qoa` to `.wav` works with the same tool (run in the experiment). PSNR is relative to full scale (16-bit), so it is level-dependent: the same encode gave PSNR 68.1 dB on the quiet file and 54.7 dB on the normalized one. Use SNR (relative to signal power) instead. — MEASURED, `qoaconv` output in my runs.
- ffmpeg `asdr` filter: "Measure Audio Signal-to-Distortion Ratio. Results are in dB per channel at end of either input." (takes two inputs). — [ffmpeg-filters, 8.51 asdr](https://ffmpeg.org/ffmpeg-filters.html)
- `astats` gives RMS and peak levels per channel and overall in dBFS. — [ffmpeg-filters, 8.59 astats](https://ffmpeg.org/ffmpeg-filters.html)
- QOA decodes at 3x the speed of Ogg Vorbis and claims better quality than ADPCM (author's claim). — [qoaformat.org](https://qoaformat.org/)
- IMA ADPCM quality: one embedded guide says roughly 30 dB SNR and a "bubbling" artifact on tonal content (secondary source, no test conditions). — [applied-ee audio codecs](https://applied-ee.github.io/embedded/docs/audio-projects/audio-formats/audio-compression-codecs/)
- MEASURED codec comparison on 20 s of the rain, SNR in dB vs the 16-bit reference at the same rate (normalized to -1 dBFS peak, nearest rounding):

| Rate | QOA | IMA ADPCM (own numpy impl.) | 8-bit mu-law | 12-bit linear (round to multiples of 16) |
| --- | --- | --- | --- | --- |
| 22.05 kHz | 27.1 | 27.6 | 37.7 | 54.9 |
| 32 kHz | 29.3 | 29.3 | 37.7 | 55.0 |
| 44.1 kHz | 32.2 | 31.2 | 37.7 | 54.5 |

  Quiet (un-normalized) versions: QOA 26.4 / 28.8 / 31.2 dB; IMA 27.8 / 29.2 / 31.3 dB; mu-law 36.2 dB; 12-bit only 40.0 dB (a 12-bit truncation of a quiet file wastes bits, which is the only place level matters for a fixed-point codec).
- MEASURED QOA bit rate: 8,925 B/s at 22.05 kHz, 12,950 B/s at 32 kHz, 17,848 B/s at 44.1 kHz (a 44.1 kHz encode was reported by qoaconv as 139.44 kbit/s). This matches the format: 3.2 bits per sample for slices, plus per-frame header and LMS state, giving about 3.24 bits per sample. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h) (8-byte frame header, 16-byte LMS state per channel, 256 slices of 8 bytes, each slice 20 samples = 3.2 bits per sample).

### Experiment design (recommended, small)
- Fixed inputs: the rain, first 30 s, plus the thunder file; a fixed random seed for dither.
- Factors: level (quiet vs normalized to -1 dBFS) x rate (22.05 / 32 / 44.1 kHz) x codec (QOA, IMA ADPCM, 8-bit mu-law, 12-bit) x optional pre-emphasis (a=0, 0.5).
- Metrics: overall SNR, per-band SNR (0-0.5, 0.5-2, 2-5, 5-8, 8-11, above 11 kHz), decoded peak vs source peak (overshoot), and output size per second.
- Listening: level-match every A/B pair to the same RMS (LUFS from `ebur128`), at the DAC's real playback level with the real mixer gain, using headphones; play the loop at least twice around the seam. ABX if possible.
- Expected outcomes (from the measurements above):
  - Level change quiet to normalized: QOA SNR within about 1 dB; no audible difference after level matching.
  - Rate 22.05 to 32 to 44.1 kHz: QOA SNR +2.2 dB and +5 dB overall (because the resampled content above 11 kHz is at least 27 dB down, the gain is mostly lower relative noise per sample at higher rate, since the same noise power spreads over more bandwidth), about +45% and +100% flash cost.
  - Mu-law 8-bit has the best SNR here (about 37.7 dB) but costs 2.5x QOA (22,050 B/s at 22.05 kHz, 8 bits/sample), and its noise is signal-proportional per-sample rather than flat. IMA 4-bit lands near QOA at the same rate with 1.24x more bits (4 vs 3.24).
  - 12-bit linear is much better in SNR but 3.7x QOA's size and loses to mu-law when the file is quiet.

### Inferences
- SNR alone does not predict how a codec sounds on noise: for noise-like rain, any waveform codec at about 3-4 bits per sample has a noise floor near the signal in the HF bands, so the listening test should concentrate on the sparkle region.
- A cheap A/B is to decode the QOA at 22.05 kHz and play it beside the same material encoded as 8-bit mu-law, which tells quickly whether remaining dislike is noise-floor related.

### Gaps
- No perceptual metric (PEAQ/ViSQOL) run; not installable without extra tooling and out of the "tool-light" constraint.
- The IMA ADPCM implementation is my own minimal one (no block headers); real IMA WAV adds 4 bytes per block, negligible at large block sizes.

## 3. Alternatives if QOA at 22.05 kHz is the bottleneck: flash cost and CPU

### Takeaway
Flash budget is not tight for the rain at 22.05 kHz (about 535 KB per minute). Going to 32 kHz costs 777 KB per minute and 44.1 kHz costs 1.07 MB per minute (measured). A 68.5 s rain at 44.1 kHz would be about 1.22 MB, plus thunder, which fits in about 3 MB. Lossy transform codecs (MP3, Opus) would be smaller but add decoder code, a seam problem for loops, and are poorly suited to noise.

### Cited Findings
- Format arithmetic: 3.2 bits per sample for slices; with the 8-byte frame header and 16-byte per-channel LMS state per 256 slices (5,120 samples) the exact rate is 2,072 B per 5,120 samples (3.2375 bits per sample), then 44.1 kHz mono = 142.8 kbit/s = 17.85 KB/s = 1.07 MB/min (matches the 139.44 kbit/s that qoaconv printed for 20 s, a little lower due to a short last frame). The 1.06 MB/min figure in the question is verified within 1%. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- MEASURED bytes per minute for QOA mono: 22.05 kHz 535,500 B; 32 kHz 777,000 B; 44.1 kHz 1,070,900 B. Current assets: rain 593,272 B (68.5 s) and thunder 169,432 B (19 s) = 762,704 B total at 22.05 kHz.
- Flash budget (3 MiB = 3,145,728 B): rain only could be up to about 352 s (22.05 kHz), 243 s (32 kHz), 176 s (44.1 kHz). With thunder at 19 s: rain 68.5 s + thunder 19 s costs 762 KB at 22.05, 1.11 MB at 32 kHz, 1.53 MB at 44.1 kHz (computed from measured rates).
- QOA decode is cheap: reference decoder about 400 lines of C, 3x faster than Ogg Vorbis (author claim). — [qoaformat.org](https://qoaformat.org/)
- Opus on small MCUs: a pico-opus benchmark gives decode time as a fraction of audio duration; fixed-point is 2x to 6x faster than float (at 133 MHz fixed-point 0.099 to 0.29, float 0.32 to 1.26 of real time depending on bitrate and frame size; at 270 MHz fixed 0.049 to 0.145). The page does not say which chip or channel count. — [dawidpieper/pico-opus](https://github.com/dawidpieper/pico-opus)
- minimp3: single-header, float decoder, 16-bit int output by default, about 30 KB binary; no Cortex-M or microcontroller numbers given. — [lieff/minimp3](https://github.com/lieff/minimp3)
- Helix fixed-point MP3 decoder: author reports real-time decoding on Pico and the Pico 2 RISC-V core with no FPU; no load percentage found. — [Helix-MP3-Decoder](https://awesome.ecosyste.ms/projects/github.com%2Flefucjusz%2Fhelix-mp3-decoder)
- A forum report (CircuitPython/Adafruit context) of mono 22 kHz MP3 on Pico 2; BackgroundAudio library reports about 527 cycles per sample for MP3 on Pico 2 (a search summary, library not identified; my arithmetic gives about 11.6 M cycles/s = about 8% of one 150 MHz core at 22.05 kHz mono). UNVERIFIED secondary.
- On Cortex-M4 at about 120 MHz, one report puts Opus fixed-point encode+decode of mono 48 kHz at about 70% CPU; 48 kHz stereo 96 kbps decode at 0.14x real time on a 168 MHz F407. — [Xiph mailing list, 2018](https://lists.xiph.org/pipermail/opus/2018-January/004118.html). No Cortex-M33 benchmark found.

### Options table (rain at 22.05/32/44.1 kHz mono; B per minute)

| Option | Flash per min | Notes |
| --- | --- | --- |
| QOA 22.05 kHz (current) | 535 KB | measured 27 dB SNR; HF noise floor about 8-11 dB SNR above 5 kHz |
| QOA 32 kHz | 777 KB | +2.2 dB SNR overall; Nyquist 16 kHz |
| QOA 44.1 kHz | 1.07 MB | +5 dB SNR overall; Nyquist 22 kHz; decoder CPU doubles per sample (still small) |
| IMA ADPCM 4-bit, 22.05 kHz | about 662 KB (4 bits, plus block headers) | same SNR as QOA at same rate, 24% more flash; trivial decoder |
| 8-bit mu-law, 22.05 kHz | 1.32 MB | 37.7 dB SNR measured, trivial decoder (table lookup), noise proportional to signal |
| 12-bit linear packed, 22.05 kHz | about 1.98 MB | very high SNR, no codec artifacts; flash heavy |
| MP3/Helix mono 22.05 kHz | about 0.2-0.5 MB depending on bitrate (UNVERIFIED; MPEG-2 LSF bitrates not looked up) | decoder code plus RAM; encoder delay/padding and frame boundaries make seamless loops awkward |
| Opus mono | small | libopus fixed-point; no M33 benchmark; per-frame transform pre-echo and noise substitution on rain unproven |

### Inferences
- Loop-length trade-off: at 22.05 kHz QOA the rain is 593 KB for 68.5 s. Moving to 32 kHz at the same 593 KB would shorten the loop to about 46 s; at 44.1 kHz to about 33 s. A 3 MB budget lets the full 68.5 s rain run at 44.1 kHz (1.22 MB) with room for thunder, so loop-length versus rate is not forced. A shorter loop only matters if more assets are added.
- The simplest upgrade path is QOA at 32 kHz with pre-emphasis experiments, since flash is plentiful; the RP2350 has CPU headroom for QOA at any of these rates (QOA is a lightweight LMS decoder; exact cycles/sample not measured).
- MP3/Opus mostly save flash that the project does not seem to need, and their quality on noise-like material at low bitrates is a known weak spot (general codec knowledge, not tested here). Not recommended unless asset count grows.
- A 2-3 kHz spectral tilt in rain means the SNR required in the 5-11 kHz band is the real constraint; 12-bit or mu-law outperforms QOA there but at 2.5-3.7x the flash.

### Gaps
- No RP2350 decode benchmarks for QOA, minimp3, Helix or Opus found; CPU cost figures are indirect (different chips, codecs).
- MP3/Opus bitrates and quality for noise at 22.05 kHz mono not looked up.
- Seamless-loop handling of MP3/Opus (encoder delay, padding) not verified from a primary source.

## 4. Level-matching metadata design

### Takeaway
After peak-normalizing every asset to the same ceiling, store one number per asset: its integrated loudness (LUFS, or equivalently RMS dBFS) measured after normalization, and have the build script convert it to a Q15 baseline gain relative to a project reference loudness. Firmware multiplies int16 samples by that Q15 gain (always at most 1.0) and by the user volume. Keep peak in a second field only for clipping checks.

### Cited Findings
- Cortex-M33 in RP2350 includes hardware single-precision FPU and DSP instructions. — [RP2350 product page](https://www.raspberrypi.com/products/rp2350/)
- QOA decodes to 16-bit samples; the encoded file stores no gain field, so level metadata must live outside the QOA (side file or generated header). — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- `ebur128` measures integrated loudness (LUFS), LRA, and true peak; the existing script already records these. `loudnorm` has `dual_mono` for mono files so that the R128 value corresponds to stereo playback, 3 LU different from a plain mono measurement. — [ffmpeg-filters, 8.97](https://ffmpeg.org/ffmpeg-filters.html)
- MEASURED: normalizing the rain to -1 dBFS sample peak puts it at about -22 dBFS RMS (loudness about -23 LUFS estimated; not measured with ebur128). The quiet original is -37 dBFS RMS / -38.3 LUFS.

### Design
- Per asset, store these fields in the build output (replace `.loudness` text file with a generated C header, one source of truth): `gain_applied_db` (what the pipeline added, for audit), `lufs` (post-normalization integrated loudness), `rms_dbfs`, `peak_dbfs`. Only `lufs` (or `rms_dbfs`) drives the mixer.
- Why loudness/RMS and not peak: after peak normalization every asset has the same peak, so peak carries no information about perceived level. Rain (steady noise, small crest factor) and thunder (rare large peaks, large crest factor) differ a lot in RMS at equal peak: this is exactly what the mixer needs to balance. LUFS is RMS with K-weighting and gating, so it better matches what is heard for noise vs rumble; RMS is simpler to compute with `astats`. Either is fine; choose LUFS because make-qoa.sh already measures it.
- Mixer baseline gain: `baseline_db = ref_lufs - asset_lufs`. Choose `ref_lufs` so that baseline is at most 0 dB for every asset, i.e. `ref_lufs = min over assets of lufs`. Then firmware never amplifies.
- Gating caveat: integrated LUFS gates out quiet portions; for a thunder stinger (mostly silence plus a burst) short-term or max momentary loudness may match perception better than integrated. UNVERIFIED which is better for this asset; compare by ear.
- Firmware representation: precompute at build time `gain_q15 = round(10^(baseline_db/20) * 32768)` (cap at 32767) and store as `uint16_t` in the generated header. No float or `pow` on the device. Mix with 32-bit math: `acc += (int32)sample * gain_q15 >> 15`, then multiply by the user volume (Q15) and saturate to int16 once at the end (Cortex-M33 DSP extension provides saturating and multiply-accumulate instructions; instruction names UNVERIFIED here).
- Headroom: if rain and thunder are both peak-normalized to -1 dBFS and mixed with baseline gains at most 1.0, the sum can still clip; sum into a 32-bit accumulator and soft or hard saturate, or reserve a few dB on the master gain.
- Where gain should sit: a single master gain for volume plus per-asset baseline in front of the mix keeps level-matching a build-time number and user volume a run-time number.

### Inferences
- With only two assets, a hand-tuned mixer ratio in `tuning.h` (per project rule: ear-tuned values live there) may be simpler than a generated LUFS table; the generated baseline gain then removes the arbitrary offset between assets and the ear-tuned numbers stay small (ratios of about 1.0). This is a design suggestion, not a researched claim.
- Storing `gain_applied_db` is for audit and reproducibility only; the mixer must not use it.

### Gaps
- Thunder LUFS and crest factor after normalization not measured (no ffmpeg available in this environment).
- ReplayGain-style or EBU R128 "target" semantics not checked against official docs (the filter page section on `ebur128` was not retrievable).
