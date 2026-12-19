#!/usr/bin/env python3
"""Perceived-loudness match of sounds, by ISO 532-1 (Zwicker, stationary).

Usage: loudness.py noise:FILE.wav loop:FILE.wav stinger:FILE.wav ...

Prints "FILE<TAB>gain in dB" for each file: the gain at which the sound is as
loud as the brown noise (the `noise` file) at its own level. The gains are never
above 0 dB, so a sound quieter than the noise keeps 0, and the noise has 0.
Playing every sound with its gain makes them
equally loud to the ear, taking the spectrum into account. Unlike LUFS (K-weighting, made
for speech and music) it models the equal-loudness contours and the masking
between critical bands, so it ranks brown noise against rain better.

The loudness depends on the playback level (low sounds lose bass first), so
the match is exact at the assumed level and approximate elsewhere.

A loop or the noise is steady: its loudness is the median over its 3 s windows. A stinger
(thunder) is loud briefly: its loudness is that of its loudest 3 s window.
"""
import sys

import numpy as np
from mosqito.sq_metrics import loudness_zwst
from scipy.io import wavfile
from scipy.signal import resample_poly

# ISO 532-1 analysis rate; MoSQITo asks for at least 48 kHz.
ANALYSIS_RATE = 48000

# Assumed playback level: a digital value of 1.0 (full scale) is this many dB
# SPL at the listener. Nothing was measured. Quiet bedroom listening is about
# 30-50 dB SPL, and the sounds sit 20-30 dB under full scale (see the .info
# files), so 80 puts them a little above that. Only the shape of the loudness curve
# depends on it, not the order of the sounds.
FULL_SCALE_DB_SPL = 80.0

# Pascals of the reference sound pressure, 0 dB SPL.
P_REF = 20e-6

# Window and hop of the analysis, in seconds. 3 s is the EBU "short-term" window.
WINDOW_S = 3
# The windows analysed: steady loops use a spread sample (the median needs no
# more), stingers the loudest ones by level. Each window costs a few hundred ms
# per gain tried.
LOOP_WINDOWS = 8
STINGER_WINDOWS = 3

# Search range and precision of the gain, in dB. 0.1 dB is far below what the
# ear can tell apart (about 1 dB).
GAIN_RANGE_DB = (-90.0, 30.0)
GAIN_STEP_DB = 0.1


def read(path):
    """The file as float (full scale is 1.0), at ANALYSIS_RATE."""
    rate, data = wavfile.read(path)
    if data.ndim != 1 or data.dtype != np.int16:
        raise SystemExit(f"{path}: not a mono 16-bit WAV")
    x = data.astype(np.float64) / 32768.0
    return resample_poly(x, ANALYSIS_RATE // np.gcd(ANALYSIS_RATE, rate), rate // np.gcd(ANALYSIS_RATE, rate))


def windows(x, kind):
    n = WINDOW_S * ANALYSIS_RATE
    if len(x) <= n:
        return [x]
    starts = np.arange(0, len(x) - n + 1, ANALYSIS_RATE)  # hop 1 s
    if kind == "stinger":
        rms = [np.sqrt(np.mean(x[s:s + n] ** 2)) for s in starts]
        starts = starts[np.argsort(rms)[-STINGER_WINDOWS:]]
    else:
        starts = starts[np.linspace(0, len(starts) - 1, LOOP_WINDOWS).astype(int)]
    return [x[s:s + n] for s in starts]


def sones(wins, gain_db, kind):
    scale = P_REF * 10 ** ((FULL_SCALE_DB_SPL + gain_db) / 20)
    values = [loudness_zwst(w * scale, ANALYSIS_RATE)[0] for w in wins]
    return max(values) if kind == "stinger" else float(np.median(values))


def match_gain_db(wins, kind, target):
    """The gain at which the sound has the loudness target, in sones."""
    low, high = GAIN_RANGE_DB
    while high - low > GAIN_STEP_DB:
        mid = (low + high) / 2
        if sones(wins, mid, kind) < target:
            low = mid
        else:
            high = mid
    return (low + high) / 2


if __name__ == "__main__":
    sounds = []
    for arg in sys.argv[1:]:
        kind, path = arg.split(":", 1)
        sounds.append((path, kind, windows(read(path), kind)))
    references = [wins for _, kind, wins in sounds if kind == "noise"]
    if len(references) != 1:
        raise SystemExit("give exactly one noise:FILE.wav, the loudness reference")
    target = sones(references[0], 0.0, "noise")
    for path, kind, wins in sounds:
        # The search step can land just above 0 for the noise itself.
        print(f"{path}\t{min(0.0, match_gain_db(wins, kind, target)) + 0.0:.1f}")
