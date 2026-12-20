"""Measure unmodified stereo PCM from QA/Reel.ps1 -Mode Performance.
Pass the previous scene.pcm as --before to compare the same inputs.
Requires NumPy and FFmpeg on the development machine only.
"""
from pathlib import Path
import argparse
import json
import subprocess

import numpy as np


def measure(name, file, seconds):
    raw = file.read_bytes()
    assert len(raw) == 32000 * seconds * 4, name
    data = np.frombuffer(raw, dtype='<i2').astype(float).reshape(-1, 2)
    rms = 20*np.log10(np.sqrt(np.mean((data/32768)**2, axis=0)))
    assert np.isfinite(rms).all() and (rms > -55).all()
    clipped = int(np.sum(np.abs(data) >= 32760))
    if name != "Previous":
        assert clipped == 0
        assert np.any(data[:, 0] != data[:, 1])
    if name == "Stress":
        assert (data[-800:] == 0).all()
        assert data[-20000:-5000].any()
    p = subprocess.run(['ffmpeg','-nostdin','-hide_banner','-f','s16le','-ar','32000',
                        '-ac','2','-i','pipe:0','-af','loudnorm=print_format=json',
                        '-f','null','-'], input=raw, capture_output=True, check=True)
    logs = p.stderr.decode('utf8', errors='replace')
    values = json.loads(logs[logs.rfind('{'):logs.rfind('}')+1])
    print(f"{name} {seconds}s: {values['input_i']} LUFS, {values['input_tp']} dBTP, "
          f"RMS L/R {rms[0]:.2f}/{rms[1]:.2f} dBFS, {clipped} samples >= 32760")
    if name != "Previous":
        assert float(values["input_tp"]) < 0, name


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument('folder', type=Path)
    parser.add_argument('--before', type=Path)
    args = parser.parse_args()
    if args.before:
        measure("Previous", args.before, 8)
    measure("Act I", args.folder/'scene.pcm', 8)
    measure("Stress", args.folder/'party.pcm', 6)
    measure("Music", args.folder/'score.pcm', 9)
    for name, seconds in (('places', 4), ('contacts', 6), ('echoes', 7), ('journey', 40)):
        path = args.folder / (name + '.pcm')
        if path.is_file():
            measure(name.title(), path, seconds)
    print("PASS stereo, peak margin and master mute in the offline mix")
