"""Sillage Act I. Rebuild the class, marsh and attack cues with Python + NumPy."""
from pathlib import Path
import numpy as np

RATE = 32000
DEST = Path(__file__).resolve().parents[1] / 'Content' / 'Score'


def render(index):
    rng = np.random.default_rng(81234 + index)
    role, hero = divmod(index - 89, 9)
    length = (.29, 1.06, .88, (.31, 1.28, .38)[hero] if role == 3 else .4)[role]
    audio = np.zeros(round(RATE * length))

    def layer(start, freq, tail, level, bend=0, air=False, rise=.002):
        at = round(start * RATE)
        out = audio[at:]
        t = np.arange(len(out)) / RATE
        env = (1 - np.exp(-t / rise)) * np.exp(-t / tail)
        if air:
            # Two neighbouring moving averages give the hiss a specific register.
            n = int(max(2, RATE / freq * .48))
            noise = rng.normal(size=len(t) + 4*n).cumsum()
            wave = (noise[2*n:-2*n] - noise[n:-3*n] -
                    .25 * (noise[4*n:] - noise[:-4*n])) / np.sqrt(n)
        else:
            wave = np.sin(2*np.pi*(freq*t + bend*tail*(1-np.exp(-t/tail))))
        out += env * wave * level

    if index == 116:  # toe, heel, suspended droplets
        layer(0, 580, .045, .86, air=True)
        layer(.026, 2750, .047, .55, air=True)
        for i in range(8):
            layer(.021*i, rng.uniform(450, 1660), .013, .35, -315)
    elif index == 117:
        for f in (63, 94, 127, 191, 262):
            layer(.01, f, .30, .45, 35, rise=.032)
        layer(.16, 810, .23, .84, air=True)
        layer(.16, 780, .27, .23, -590)
    elif index == 118:
        layer(0, 2420, .068, .64, air=True)
        layer(.064, 410, .072, 1, air=True)
        layer(.059, 102, .064, .82, 186)
    else:
        tail = (.067, .244, .172)[role]
        base = (312, 104, 482, 624, 330, 123, 986, 185, 147)[hero]
        if hero == 6:  # unpitched breath, ice needles, then an expanding crystal
            layer(0, 3650, tail, .43, air=True, rise=.017)
            for i in range((4, 13, 17)[role]):
                at = i * (.019, .043, .024)[role]
                f = base * (1, 1.5, 2, 2.51, 3)[(i*(1+role)) % 5]
                layer(at, f, .043+tail*.31, .46, 43)
                layer(at, f*1.012, .031+tail*.25, .17)
                layer(at, 6650, .008, .13, air=True)
            if role:
                layer(.078, base/2, tail, .43, 16, rise=.055)
        elif hero in (0, 1, 5):
            # Sweeping steel, granite impacts and a ragged double cut.
            for j in range((1, (4, 3, 6)[(0, 1, 5).index(hero)], 2)[role]):
                at = (.115 if role == 2 else .128)*j
                layer(at, (2300 if hero == 0 else 740), .068, .88, air=True, rise=.011)
                layer(at+.034, base, tail*.58, .8, base*(1.3 if hero == 1 else .5))
                layer(at+.035, base*(3.73 if hero == 0 else 2.11), tail*.76, .41, 27)
                if hero == 5:
                    layer(at+.078, 2600, .054, .72, air=True)
        elif hero in (2, 3):
            for j in range((1, 5, 7)[role]):
                at = (.113 if role == 1 else .052)*j
                layer(at, 3150, .047, .5, air=True)
                layer(at, base*(1+j*.072), .056, .62, 370 if hero == 2 else -320)
                layer(at+.008, base*1.95, tail*.4, .28, -84)
                if hero == 3:
                    layer(at+.014, 1220, .029, .81, air=True)
        else:
            tones = ((1,1.25,1.5,2), (2,1.5,1.2,1), (1,1.19,1.49,.5))[(4,7,8).index(hero)]
            for j, ratio in enumerate(tones):
                at = j*(.013, .082, .041)[role]
                layer(at, base*ratio, tail, .56, 6 if hero==4 else 68, rise=.009)
                layer(at, base*ratio*2.013, tail*.74, .22, -6)
                if hero == 8:
                    layer(at, 1450, .019, .79, air=True)
            layer(0, 1120 if hero!=4 else 3420, tail*.72, .46, air=True)
    audio *= np.minimum(1, np.arange(len(audio))[::-1]/780)
    audio = np.tanh(audio / np.max(np.abs(audio)) * 1.65)
    stereo = np.column_stack((audio, audio*.88 + np.roll(audio, 9)*.12))
    stereo[:9, 1] = stereo[:9, 0]
    return (stereo * 27200).astype('<i2')


if __name__ == '__main__':
    for cue in range(89,119):
        render(cue).tofile(DEST / f's{cue-5}.pcm')
