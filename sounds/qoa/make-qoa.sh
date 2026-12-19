#!/usr/bin/env bash
# Converts ../original/loops/* to looping QOA files in loops/ here, and
# ../original/stingers/* to QOA files in stingers/ here, without a loop seam.
# Each output keeps the name of its original, so it maps to its license row.
# Outputs are never deleted: the firmware picks one in CMakeLists.txt.
#
# Needs: ffmpeg (with libsoxr), gcc and g++ (for third_party/qoa/qoaconv.c and
# the noise), and python3 with venv (the loudness model, see ../processing/loudness.py).
# Usage: [RATE=hz] [PREEMPHASIS=a] sounds/qoa/make-qoa.sh
#
# Everything up to the last step runs in float, so only one rounding to 16 bits
# happens. Steps per file (the loop seam only for loops, not stingers):
#   1. Mono, RATE, float (soxr resampler), without the seconds before Start (s)
#      in the table of ../original/README.md.
#   2. Loop seam: the first FADE seconds are crossfaded into the end, so the
#      last sample flows into the first one when playback wraps around.
#   3. Gain so the true peak is PEAK_DBFS.
#   4. Optional pre-emphasis, then the one rounding to 16 bits (with dither).
#   5. QOA encode.
#   6. <name>.info: rate, pre-emphasis and the level of the sound as the
#      firmware plays it (after de-emphasis), see docs/requirements.md.
# Last, match_db of every sound is measured against the firmware's brown noise
# (sounds/noise.info), the loudness reference.
set -euo pipefail

# Mono at RATE is the format picked in docs/requirements.md. The firmware plays
# at the rate of the files: CMake reads it from the .info files.
RATE=${RATE:-22050}
# Pre-emphasis a of the filter x[n] - a * x[n-1]; the firmware undoes it. QOA's
# noise is flat while rain falls toward high frequencies, so it lifts the
# highs before encoding and the de-emphasis lowers the noise there. 0 is off.
PREEMPHASIS=${PREEMPHASIS:-0}
# Seam crossfade, in seconds. Rain is not stationary, so a longer overlap hides
# the seam better. It shortens a short recording's loop by the same time.
FADE=2
# Longest loop (after the seam) and stinger, in seconds: the flash slot of each
# holds that much (CMakeLists.txt). A longer recording is cut to fit.
LOOP_MAX_S=60
STINGER_MAX_S=20
# Fade-out at the end of a cut stinger: long enough not to sound cut off.
STINGER_FADE_S=2
# True peak after the gain. The samples are quiet at the source: lifting them
# fills the 16 bits (rounding noise matters less) and gives the mixer a known
# level. The margin under full scale leaves room for the codec to overshoot.
PEAK_DBFS=-3
# True peak limit, in dBFS, for a file that must not clip once pre-emphasised.
CLIP_DBFS=0

here=$(cd "$(dirname "$0")" && pwd)
src=$here/../original
proc=$here/../processing
qoa_src=$here/../../third_party/qoa
tools=$here/../../build/qoa-tools
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tools"
if [ ! -x "$tools/qoaconv" ]; then
    gcc -std=gnu99 -O3 "$qoa_src/qoaconv.c" -o "$tools/qoaconv" -lm
fi
# Python with the loudness model (ISO 532-1), in a venv under build/.
python=$here/../../build/venv/bin/python
if [ ! -x "$python" ]; then
    python3 -m venv "$here/../../build/venv"
    "$here/../../build/venv/bin/pip" install --quiet -r "$proc/requirements.txt"
fi

ff() { ffmpeg -nostdin -loglevel error -y "$@"; }

# measure WAV: EBU R128 scan, the frame log goes to $tmp/ebur128.log.
measure() {
    ffmpeg -nostdin -nostats -i "$1" -af ebur128=peak=true -f null - 2> "$tmp/ebur128.log"
}

# field NAME: value after "NAME:" in the summary of the last measure.
field() {
    sed -n '/Summary:/,$p' "$tmp/ebur128.log" | awk -v n="$1:" '$1 == n {print $2; exit}'
}

# max_of TAG: highest value after TAG (M: or S:) in the frame log of the last measure.
max_of() {
    awk -v tag="$1" '/ t: /{for (i = 1; i < NF; i++) if ($i == tag && (m == "" || $(i+1) > m)) m = $(i+1)} END {print m}' "$tmp/ebur128.log"
}

# convert DIR LOOP: converts every sound in DIR to the matching folder here.
convert() {
    local dir=$1 loop=$2 out=$here${1#"$src"}
    mkdir -p "$out"
    for f in "$dir"/*.wav "$dir"/*.flac "$dir"/*.mp3 "$dir"/*.m4a; do
        [ -e "$f" ] || continue
        name=$(basename "${f%.*}")
        master=$tmp/$name.master.wav
        ff -i "$f" -af "aresample=resampler=soxr:precision=28:osr=$RATE" -ac 1 -c:a pcm_f32le "$master"
        # Start (s) column of the license table: what comes before is cut.
        start=$(awk -F'|' -v f="$(basename "$f")" 'index($3, f) {gsub(/ /, "", $4); print $4}' "$src/README.md")
        if [ -z "$start" ]; then
            echo "$name: no row in sounds/original/README.md" >&2
            exit 1
        fi
        if [ "$start" != 0 ]; then
            ff -i "$master" -af "atrim=start=$start,asetpts=PTS-STARTPTS" -c:a pcm_f32le "$tmp/start.wav"
            mv "$tmp/start.wav" "$master"
        fi
        if [ "$loop" = 1 ]; then
            # Output = input[FADE..LOOP_MAX_S+FADE] crossfaded into input[0..FADE].
            # qsin is equal-power, right for uncorrelated noise like rain.
            # Input 0 supplies the body, input 1 the head.
            ff -i "$master" -i "$master" -filter_complex \
                "[0]atrim=start=$FADE:end=$((LOOP_MAX_S + FADE)),asetpts=PTS-STARTPTS[a];[1]atrim=end=$FADE,asetpts=PTS-STARTPTS[b];[a][b]acrossfade=d=$FADE:c1=qsin:c2=qsin" \
                -c:a pcm_f32le "$tmp/loop.wav"
            mv "$tmp/loop.wav" "$master"
        elif awk -v d="$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$master")" \
            -v max=$STINGER_MAX_S 'BEGIN {exit !(d > max)}'; then
            ff -i "$master" -af "atrim=end=$STINGER_MAX_S,afade=t=out:st=$((STINGER_MAX_S - STINGER_FADE_S)):d=$STINGER_FADE_S" \
                -c:a pcm_f32le "$tmp/cut.wav"
            mv "$tmp/cut.wav" "$master"
        fi

        measure "$master"
        gain=$(awk -v want=$PEAK_DBFS -v have="$(field Peak)" 'BEGIN {printf "%.2f", want - have}')
        # Triangular dither: the one rounding to 16 bits. It keeps the quiet
        # tails (thunder) free of rounding distortion.
        round=aresample=out_sample_fmt=s16:dither_method=triangular
        played=$tmp/$name.played.wav
        ff -i "$master" -af "volume=${gain}dB:precision=float,$round" -c:a pcm_s16le "$played"
        encoded=$played
        if [ "$PREEMPHASIS" != 0 ]; then
            encoded=$tmp/$name.encoded.wav
            ff -i "$master" -af "volume=${gain}dB:precision=float,biquad=b0=1:b1=-$PREEMPHASIS:b2=0:a0=1:a1=0:a2=0,$round" \
                -c:a pcm_s16le "$encoded"
            measure "$encoded"
            if awk -v p="$(field Peak)" -v c=$CLIP_DBFS 'BEGIN {exit !(p >= c)}'; then
                echo "$name: pre-emphasis $PREEMPHASIS clips (true peak $(field Peak) dBFS)" >&2
                exit 1
            fi
        fi
        "$tools/qoaconv" "$encoded" "$out/$name.qoa"

        # Level of what the firmware plays: the sound without pre-emphasis.
        # The EBU R128 figures are for reference; the mixer uses match_db.
        measure "$played"
        {
            echo "rate_hz=$RATE"
            echo "preemphasis=$PREEMPHASIS"
            echo "gain_applied_db=$gain"
            echo "integrated_lufs=$(field I)"
            echo "max_short_term_lufs=$(max_of S:)"
            echo "max_momentary_lufs=$(max_of M:)"
            echo "loudness_range_lu=$(field LRA)"
            echo "true_peak_dbfs=$(field Peak)"
        } > "$out/$name.info"
        kept=$tmp/kept/$kind/$name.wav
        mkdir -p "$(dirname "$kept")"
        cp "$played" "$kept"
        match_args+=("$kind:$kept")
        info_of[$kept]=$out/$name.info
    done
}

declare -A info_of
match_args=()
kind=loop
convert "$src/loops" 1
kind=stinger
convert "$src/stingers" 0

# The brown noise is generated by the firmware: measure the same code.
g++ -O2 -o "$tools/noise-pcm" "$proc/noise-pcm.cpp" "$here/../../src/noise.cpp"
noise=$tmp/noise.wav
"$tools/noise-pcm" "$RATE" 60 | ff -f s16le -ar "$RATE" -ac 1 -i - -c:a pcm_s16le "$noise"
match_args+=("noise:$noise")
info_of[$noise]=$here/../noise.info
echo "rate_hz=$RATE" > "$here/../noise.info"

# match_db: the gain that makes each sound as loud to the ear as the brown noise.
while IFS=$'\t' read -r wav gain; do
    echo "match_db=$gain" >> "${info_of[$wav]}"
done < <("$python" "$proc/loudness.py" "${match_args[@]}")
