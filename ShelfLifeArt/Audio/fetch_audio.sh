#!/usr/bin/env bash
# Download ElevenLabs generations listed in a manifest (key<TAB>group<TAB>url) and convert to
# 48 kHz 16-bit WAV for Unreal import. Usage: fetch_audio.sh <manifest.tsv> <outdir> [mono|stereo]
set -euo pipefail
MAN="$1"; OUT="$2"; CH="${3:-mono}"
AC=1; [ "$CH" = "stereo" ] && AC=2
mkdir -p "$OUT/_mp3"
tail -n +2 "$MAN" | while IFS=$'\t' read -r key group url; do
  [ -z "$key" ] && continue
  [ -f "$OUT/$key.wav" ] && { echo "skip $key"; continue; }
  curl -sSfL -o "$OUT/_mp3/$key.mp3" "$url"
  ffmpeg -nostdin -loglevel error -y -i "$OUT/_mp3/$key.mp3" -ar 48000 -ac "$AC" -sample_fmt s16 "$OUT/$key.wav"
  echo "ok $key"
done
