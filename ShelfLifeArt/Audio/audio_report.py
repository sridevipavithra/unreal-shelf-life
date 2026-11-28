"""Audio health report for Shelf Life (used by the /optimize-audio skill).

    python ShelfLifeArt/Audio/audio_report.py              # report only
    python ShelfLifeArt/Audio/audio_report.py --fix        # write fixed copies to ShelfLifeArt/Audio/_optimized/

Per file (ffmpeg / ffprobe on PATH): integrated loudness (LUFS), true peak (dBTP), duration, sample rate, channels,
leading and trailing silence, each checked against the targets below. Across the project: sounds the C++ asks for
that don't exist, and voice lines no code can ever play. --fix never touches the originals: it loudness-normalises,
trims silence and converts format into _optimized/ for review; replacing the originals is a separate, deliberate step.
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

AUDIO = Path(__file__).resolve().parent
SOURCE = AUDIO.parent.parent / "ShelfLife" / "Source"

# Targets per group. Voice sits on top of the mix, music under it; SFX are judged by peak (short sounds make
# integrated loudness unreliable). Silence limits keep lip-sync and cue timing tight.
TARGETS = {
    "VO":    {"lufs": -18.0, "tol": 2.0, "peak": -1.0, "rate": 48000, "channels": 1, "lead": 0.15, "trail": 0.40},
    "SFX":   {"lufs": None,  "tol": None, "peak": -1.0, "rate": 48000, "channels": 1, "lead": 0.05, "trail": 1.00},
    "Music": {"lufs": -20.0, "tol": 2.0, "peak": -1.0, "rate": 48000, "channels": 2, "lead": 0.50, "trail": 2.00},
}
SILENCE_DB = -50


def run(args):
    return subprocess.run(args, capture_output=True, text=True, encoding="utf-8", errors="replace")


def probe(path):
    out = run(["ffprobe", "-v", "error", "-select_streams", "a:0", "-show_entries", "stream=sample_rate,channels:format=duration",
               "-of", "json", str(path)])
    data = json.loads(out.stdout or "{}")
    stream = (data.get("streams") or [{}])[0]
    return float(data.get("format", {}).get("duration", 0)), int(stream.get("sample_rate", 0)), int(stream.get("channels", 0))


def loudness(path):
    err = run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(path), "-af", "loudnorm=print_format=json", "-f", "null", "-"]).stderr
    block = err[err.rfind("{"):err.rfind("}") + 1]
    try:
        stats = json.loads(block)
        return float(stats["input_i"]), float(stats["input_tp"])
    except (ValueError, KeyError):
        return None, None


def silences(path, duration):
    err = run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(path), "-af", f"silencedetect=noise={SILENCE_DB}dB:d=0.02", "-f", "null", "-"]).stderr
    starts = [float(x) for x in re.findall(r"silence_start: ([\d.]+)", err)]
    ends = [float(x) for x in re.findall(r"silence_end: ([\d.]+)", err)]
    lead = ends[0] if starts and starts[0] < 0.01 and ends else 0.0
    trail = duration - starts[-1] if starts and (len(ends) < len(starts) or ends[-1] >= duration - 0.01) else 0.0
    return lead, max(trail, 0.0)


def check(group, path):
    t = TARGETS[group]
    duration, rate, channels = probe(path)
    lufs, peak = loudness(path)
    lead, trail = silences(path, duration)
    issues = []
    if t["lufs"] is not None and lufs is not None and abs(lufs - t["lufs"]) > t["tol"]:
        issues.append(f"loudness {lufs:.1f} LUFS (target {t['lufs']:.0f} +/-{t['tol']:.0f})")
    if peak is not None and peak > t["peak"]:
        issues.append(f"true peak {peak:.1f} dBTP (max {t['peak']:.0f})")
    if rate != t["rate"]:
        issues.append(f"{rate} Hz (want {t['rate']})")
    if channels != t["channels"]:
        issues.append(f"{channels} ch (want {t['channels']})")
    if lead > t["lead"]:
        issues.append(f"{lead:.2f} s silence at start (max {t['lead']})")
    if trail > t["trail"]:
        issues.append(f"{trail:.2f} s silence at end (max {t['trail']})")
    return {"file": f"{group}/{path.name}", "group": group, "duration": duration, "lufs": lufs, "peak": peak, "issues": issues}


def code_references():
    """Sound names the C++ plays (SFX_/MUS_/AMB_ literals) and the LOCTEXT keys of spoken lines."""
    text = "\n".join(p.read_text(encoding="utf-8", errors="replace") for p in SOURCE.rglob("*.cpp"))
    sounds = set(re.findall(r'TEXT\("((?:SFX|MUS|AMB)_[A-Za-z0-9_]+)"\)', text))
    keys = set(re.findall(r'LOCTEXT\("([A-Za-z0-9_]+)"', text))
    return sounds, keys


def fix(result, out_dir):
    group = result["group"]
    t = TARGETS[group]
    src = AUDIO / result["file"]
    dst = out_dir / result["file"]
    dst.parent.mkdir(parents=True, exist_ok=True)
    trim = f"silenceremove=start_periods=1:start_threshold={SILENCE_DB}dB,areverse,silenceremove=start_periods=1:start_threshold={SILENCE_DB}dB,areverse"
    level = f"loudnorm=I={t['lufs']}:TP={t['peak']}:LRA=11" if t["lufs"] is not None else f"alimiter=limit={10 ** (t['peak'] / 20):.3f}"
    run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(src), "-af", f"{trim},{level}",
         "-ar", str(t["rate"]), "-ac", str(t["channels"]), "-sample_fmt", "s16", str(dst)])
    return dst


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--fix", action="store_true", help="write fixed copies of flagged files to _optimized/")
    parser.add_argument("--json", action="store_true", help="print machine-readable results")
    args = parser.parse_args()

    results = []
    for group in TARGETS:
        for path in sorted((AUDIO / group).glob("*.wav")):
            results.append(check(group, path))

    sounds, keys = code_references()
    present = {Path(r["file"]).stem for r in results}
    missing = sorted(s for s in sounds if s not in present)
    orphans = sorted(r["file"] for r in results if r["group"] == "VO"
                     and not any(f"VO_{k}_" in Path(r["file"]).name for k in keys))
    unused_sfx = sorted(r["file"] for r in results if r["group"] != "VO" and Path(r["file"]).stem not in sounds)

    if args.json:
        print(json.dumps({"files": results, "missing": missing, "orphan_vo": orphans, "unused": unused_sfx}, indent=2))
        return 0

    flagged = [r for r in results if r["issues"]]
    print(f"{len(results)} files checked, {len(flagged)} with issues\n")
    for r in flagged:
        print(f"  {r['file']}: " + "; ".join(r["issues"]))
    total = sum(r["duration"] for r in results)
    print(f"\nTotal audio: {total / 60:.1f} min")
    print(f"\nPlayed by code but missing ({len(missing)}): " + (", ".join(missing) or "none"))
    print(f"Voice lines no code can play ({len(orphans)}): " + (", ".join(orphans) or "none"))
    print(f"Sounds not referenced by name in C++ ({len(unused_sfx)}; may be played by data or Blueprints): " + (", ".join(unused_sfx) or "none"))

    if args.fix and flagged:
        out_dir = AUDIO / "_optimized"
        for r in flagged:
            fix(r, out_dir)
        print(f"\nFixed copies of {len(flagged)} files written to {out_dir} (originals untouched).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
