"""Validate rendered stereo PCM for the Act I mix. Run after generating Timbres.py."""
from pathlib import Path
import sys
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Tools'))
from Timbres import render, RATE, DEST


def main():
    unique = set()
    for cue in range(89, 119):
        data = (DEST / f"s{cue-5}.pcm").read_bytes()
        assert data == render(cue).tobytes(), cue
        assert data not in unique, cue
        unique.add(data)
        mix = np.frombuffer(data, dtype='<i2').reshape(-1, 2).astype(float) / 32768
        assert 0.25 < len(mix)/RATE < 1.5
        assert np.isfinite(mix).all() and .4 < np.abs(mix).max() < .85
        assert np.abs(mix.mean()) < .025
        assert np.abs(mix[[0,-1]]).max() < .005
        if cue == 113:
            energy = np.abs(np.fft.rfft(mix.mean(axis=1)))**2
            bass = energy[np.fft.rfftfreq(len(mix), 1/RATE) < 170].sum() / energy.sum()
            assert bass < .015
            print(f"PASS ice technique energy below 170 Hz {bass:.3%}")
    print("PASS 30 unique deterministic stereo cues, 32000 Hz, peak margin, DC and fades")


if __name__ == "__main__":
    main()
