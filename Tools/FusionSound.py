"""Render just the three fusion cues. Python 3 + NumPy, 32 kHz signed stereo LE."""
from pathlib import Path
import numpy as np

SR = 32000
SCORE = Path(__file__).resolve().parents[1] / 'Content' / 'Score'


class Cue:
    def __init__(self, slot, duration):
        self.slot = slot
        self.rng = np.random.default_rng(50200 + slot)
        self.t = np.arange(round(SR * duration)) / SR
        self.mix = np.zeros((len(self.t), 2))

    def pulse(self, start, attack, decay):
        u = np.maximum(0, self.t - start)
        return -np.expm1(-u / attack) * np.exp(-u / decay)

    def air(self, hz, width):
        # Band-limited noise; width is the spread in octaves.
        f = np.maximum(1, np.fft.rfftfreq(len(self.t), 1 / SR))
        shape = np.exp(-.5 * (np.log2(f / hz) / width)**2)
        shape[(f < 55) | (f > 10200)] = 0
        phase = self.rng.uniform(-np.pi, np.pi, len(f))
        a = np.fft.irfft(shape * np.exp(1j * phase), len(self.t))
        return a / a.std()

    def add(self, signal, pan=0.):
        self.mix += signal[:, None] * np.sqrt([1 - pan, 1 + pan])

    def strike(self, at, start_hz, final_hz, glide, decay, gain, pan=0., attack=.001):
        u = np.maximum(0, self.t - at)
        cycles = final_hz * u - (start_hz - final_hz) * glide * np.expm1(-u / glide)
        self.add(gain * np.sin(2 * np.pi * cycles) * self.pulse(at, attack, decay), pan)

    def write(self, reflections):
        dry = self.mix.copy()
        for delay, level in reflections:
            n = round(delay * SR)
            self.mix[n:] += level * dry[:-n, ::-1]
        samples = np.tanh(self.mix * (1.45 / np.abs(self.mix).max()))
        # Fade in/out on both channels and cancel DC without breaking the fades.
        fade = np.minimum(1, self.t * 1350) * np.minimum(1, self.t[::-1] * 28)
        samples -= np.average(samples, axis=0, weights=fade)
        samples *= fade[:, None]
        pcm = np.rint(samples * (23300 / np.abs(samples).max())).astype('<i2')
        assert pcm.shape == self.mix.shape and not pcm[[0, -1]].any()
        assert np.abs(pcm.mean(axis=0)).max() < 1
        path = SCORE / f's{self.slot - 5}.pcm'
        pcm.tofile(path)
        power = (pcm / 32768.)**2
        print(path.name, len(pcm), 'frames, RMS %.1f dBFS' % (10*np.log10(power.mean())))


def steam():
    # A hot pressure front, then a wide jet of steam and falling ice chips.
    c = Cue(50, .64)
    c.strike(0, 255, 72, .022, .068, 1.5)
    c.add(c.air(525, .69) * c.pulse(0, .001, .049) * .88)
    for pan in (-.55, .55):
        c.add(c.air(3300, .64) * c.pulse(.006, .017, .112) * .39, pan)
        c.add(c.air(1450, .41) * c.pulse(.027, .053, .139) * .23, pan)
    for at in (.002, .013, .041, .069, .107, .157, .228, .32):
        hz = c.rng.uniform(1650, 3900)
        pan = c.rng.uniform(-.77, .77)
        c.strike(at, hz * 1.07, hz, .004, .035, .67 * np.exp(-5 * at), pan)
        c.add(c.air(2900, .52) * c.pulse(at, .0004, .009) * .23, pan)
    c.write([(.027, .11), (.073, .06)])


def prison():
    # Eight bright tips grow in two sets. The latch lands at maximum height.
    c = Cue(51, .83)
    c.strike(0, 535, 151, .018, .068, .90)
    c.add(c.air(1190, .85) * c.pulse(0, .001, .035) * .66)
    for i, hz in enumerate((587.33, 880, 1174.66, 1760, 587.94, 881, 1175.89, 2637)):
        at, pan = .008 + i * .009, .66 * np.cos(i * np.pi / 4)
        c.strike(at, hz * 1.034, hz, .007, .179, .33, pan)
        c.strike(at, hz * 2.69, hz * 2.675, .014, .043, .14, -pan)
    c.strike(.08, 355, 117, .009, .054, 1.04)
    c.add(c.air(2360, .69) * c.pulse(.08, .0006, .018) * .43)
    c.write([(.017, .14), (.044, .09), (.091, .085), (.137, .047)])


def soul():
    # Sudden ignition and two rising, gently beating vocal resonances.
    c = Cue(52, .76)
    c.strike(0, 184, 64, .024, .105, 1.12)
    c.add(c.air(474, .68) * c.pulse(0, .002, .062) * .71)
    for i, hz in enumerate((146.83, 148.24)):
        at, pan = .018 * i, .49 if i else -.49
        breath = c.pulse(at, .025, .131)
        c.add((.37*c.air(603, .32) + .14*c.air(1630, .27)) * breath, pan)
        for partial, level in ((1,.23), (2,.31), (3,.14), (4,.092), (6,.038)):
            c.strike(at, hz * partial * .73, hz * partial, .074, .166, level, pan, .034)
    for at in c.rng.uniform(.005, .31, 15):
        c.add(c.air(2280, .67) * c.pulse(at, .0005, .008) * .16, c.rng.uniform(-.67,.67))
    c.write([(.021, .11), (.062, .093), (.105, .057)])


if __name__ == '__main__':
    SCORE.mkdir(parents=True, exist_ok=True)
    steam()
    prison()
    soul()
