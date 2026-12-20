"""Act I, its nine synchronized combat parts and the fallback arrangements.

All lengths are in seconds except the beat patterns. Every site repeats the
same harmony over three eight-bar statements, so its combat part can join at
any point. Stage supplies the deterministic instruments, room and loop seam.
"""

from functools import lru_cache

import numpy as np

import Chamber as C

R = C.RATE
# tonic MIDI, bass motion, featured voice, written melody per bar (semitones from tonic),
# phrase movement, weight of rhythmic accompaniment
parts = [
    (
        48,
        [3, -2, 0, 5, 3, 0, -2, 0],
        "harp",
        "15 10 7 / 5 10 14 17 / 15 12 7 / 8 5 / 3 7 10 15 / 12 7 3 / 5 10 14 / 12",
        1,
    ),
    (
        45,
        [0, 3, -2, 5, 0, -4, 5, -5],
        "horn",
        "0 7 12 / 10 7 3 / 5 2 5 10 / 8 7 5 / 7 12 15 / 12 8 / 5 8 7 / 4",
        2,
    ),
    (
        50,
        [0, 5, 3, -2, -4, -2, 0, -5],
        "reed",
        "3 7 8 7 / 5 3 0 / 10 7 3 / 2 5 / 8 12 10 / 5 7 5 / 3 0 3 7 / 4",
        1,
    ),
    (
        48,
        [0, 0, -4, -2, 3, -2, 5, 7],
        "strings",
        "12 7 12 14 / 15 12 / 8 7 8 12 / 10 5 / 7 10 15 / 14 10 / 8 5 3 5 / 7",
        3,
    ),
    (
        50,
        [0, -1, 0, -4, 5, 3, -2, -5],
        "horn",
        "0 0 7 / 6 2 / 7 3 0 / 8 7 / 5 8 12 / 10 7 3 / 5 2 5 / 4 7",
        4,
    ),
    (
        48,
        [0, 3, 5, 0, -4, 3, -2, 0],
        "pipe",
        "12 15 19 / 22 19 15 10 / 17 15 12 / 7 12 / 15 12 8 / 10 15 19 / 17 14 10 14 / 12",
        1,
    ),
    (
        50,
        [0, -4, -2, 5, 3, -4, -5, 0],
        "harp",
        "12 7 3 7 / 8 12 15 / 17 14 10 / 12 8 / 7 10 15 / 12 8 7 / 4 7 10 / 12",
        0,
    ),
    (
        45,
        [0, -5, 0, 3, -4, 5, -1, 0],
        "cello",
        "0 3 7 / 2 0 / 3 7 12 / 10 7 / 8 7 3 / 5 8 / 6 2 -1 / 0",
        0,
    ),
    (
        50,
        [0, -2, 3, 5, 0, -4, -2, -5],
        "strings",
        "7 12 7 3 / 5 10 14 / 15 10 7 / 8 12 17 / 15 12 7 / 8 3 8 12 / 10 14 17 / 16 7",
        3,
    ),
    (
        50,
        [0, -4, 3, -2, 5, 0, -5, 0],
        "pipe",
        "7 12 14 15 / 12 8 7 / 10 15 19 / 17 14 / 12 8 5 7 / 3 7 12 / 14 10 7 / 12",
        1,
    ),
    (
        45,
        [0, 1, 0, -4, 5, 1, -1, 0],
        "horn",
        "0 7 0 / 1 8 5 / 7 3 0 / 8 7 3 / 5 8 12 / 13 8 / 6 2 -1 / 0 7",
        5,
    ),
]
labels = ["act" + str(i) for i in range(9)] + ["m0", "s184"]
# Use the menu and second phase tempi at their original positions in SONGS.
timing = (*range(10), 13)


@lru_cache(72)
def choir(pitch):
    # Vowel-like voiced harmonic bed with a slow vibrato. No sampled voices.
    t = np.arange(R * 5) / R
    hz = 440 * 2 ** ((pitch - 69) / 12)
    a = t * 2 * np.pi * hz + 0.12 * np.sin(t * 29 + pitch) + 0.23 * np.sin(t * 8)
    x = np.zeros(len(t))
    for h in range(1, 15):
        f = hz * h
        amp = (
            0.4
            + 2.1 * np.exp(-(((f - 595) / 210) ** 2))
            + 1.18 * np.exp(-(((f - 1030) / 185) ** 2))
            + 0.75 * np.exp(-(((f - 2460) / 420) ** 2))
        ) / h
        x += amp * np.sin(a * h + 0.13 * h * h)
    return x / np.max(abs(x))


def pad(stage, pitch, at, span, v, pan):
    x = choir(pitch)[: int(R * span)].copy()
    C.fade(x, 0.42, True)
    C.fade(x, 0.65, False)
    stage.place(x, at, v, pan)


@lru_cache(6)
def drum(high):
    t = np.arange(int(R * 1.26)) / R
    f = 72 if not high else 109
    phase = 2 * np.pi * (f * t + 4.6 * (1 - np.exp(-27 * t)))
    x = np.sin(phase) * np.exp(-5.5 * t) + 0.54 * np.sin(phase * 1.56) * np.exp(-7.9 * t)
    x += 0.36 * np.sin(phase * 2.28) * np.exp(-14 * t) + 0.17 * np.sin(phase * 3.73) * np.exp(-12 * t)
    x *= np.clip(t / 0.0024, 0, 1)
    C.fade(x, 0.23, False)
    return x


def drum_hit(stage, t, v, high=0, pan=0):
    stage.place(drum(high), t, v, pan)
    stage.play("skin" if high else "bass", -1 if high else -4, t - 0.012, 1.31, v * 1.7, pan)


def arrangement(i):
    tonic, roots, lead, line, force = parts[i]
    lines = [list(map(int, z.split())) for z in line.split(" / ")]
    bpm, meter = C.SONGS[timing[i]][:2]
    beat = 60 / bpm
    bars = 24 if i < 9 else 16
    span = meter * beat
    a = C.Stage(bars * span, 24876 + i, True)
    b = C.Stage(8 * span, 53256 + i, True)
    P = a.play
    Q = b.play
    for bar in range(bars):
        at = bar * span
        k = bar % 8
        phrase = bar // 8
        base = roots[k]
        root = tonic + base
        minor = base in (0, 5, -1)
        triad = [0, 3 if minor else 4, 6 if base == -1 else 7, 12, 15 if minor else 16, 19]
        # Sustained foundation. Staggered entrances and moving inner strings.
        P(
            "cello",
            root - 12 if root >= 46 else root,
            at - 0.058,
            span + 0.35,
            0.36 + 0.034 * force,
            -0.15,
        )
        P("strings", root + triad[1] + 12, at - 0.11, span + 0.57, 0.18 + 0.027 * phrase, 0.49)
        P("strings", root + triad[2] + 12, at + 0.045, span + 0.34, 0.16, -0.55)
        if i in (4, 7, 9, 10, 6) or phrase == 2:
            pad(a, root + 12, at - 0.21, span + 0.84, 0.156 if i in (6, 7, 10) else 0.085, 0.27)
            pad(a, root + triad[2], at - 0.13, span + 0.66, 0.11, -0.36)
        if (force >= 2 or phrase == 1) and (i != 10 or k % 2):
            for j in range(2 * meter):
                if j % 2 and (force < 3 or i == 4):
                    continue
                if i == 8 and j in (2, 5, 6):
                    continue
                if j % 4 == 2 and (bar + j) % 3 == 0:
                    continue
                n = root + triad[[0, 2, 3, 2, 1, 2, 3, 1][j % 8]]
                P(
                    "bow",
                    n - 12 if n > 60 else n,
                    at + beat * j / 2 - 0.009,
                    0.27,
                    0.32 if j % 4 else 0.52,
                    -0.22 + 0.08 * (j % 4),
                )
        if force < 3 or phrase != 1:
            for j in range(meter * 2):
                if k in (3, 7) and j >= meter:
                    continue
                if force >= 2 and j % 2:
                    continue
                if i == 7 and j % 3:
                    continue
                pos = (
                    [0, 2, 3, 4, 5, 3, 4, 2, 3, 1, 2, 3]
                    if bar % 2 == 0
                    else [0, 1, 2, 4, 3, 2, 5, 4, 1, 2, 3, 4]
                )[j]
                P(
                    "harp",
                    root + triad[pos] + (12 if force < 2 and j % 3 == 2 else 0),
                    at + beat * 0.5 * j + a.rng.uniform(-0.014, 0.014),
                    1.5,
                    (0.46 if not j else 0.36) * (0.75 if i == 6 else 1),
                    -0.43 + 0.07 * j,
                )
        # The second and third statements change players and articulation.
        motif = lines[k]
        who = lead if phrase != 1 else ("strings" if lead not in ("strings", "cello") else "horn")
        rhythm = {1: [0], 2: [0, 0.56], 3: [0, 0.375, 0.62], 4: [0, 0.25, 0.375, 0.625]}[len(motif)]
        if meter == 3 and len(motif) == 3:
            rhythm = [0, 0.33, 0.67]
        if meter == 6 and len(motif) == 4:
            rhythm = [0, 0.33, 0.5, 0.667]
        for j, n in enumerate(motif):
            pitch = tonic + n
            if who == "pipe" and pitch < 62:
                pitch += 12
            if who == "horn" and pitch > 62:
                pitch -= 12
            if who == "strings" and pitch < 57:
                pitch += 12
            t = at + rhythm[j] * span
            dur = ((rhythm + [1])[j + 1] - rhythm[j]) * span
            v = (0.77 if who in ("pipe", "harp") else 0.55 if who == "reed" else 0.69) * (
                1 if j == 0 else 0.87
            )
            if k == 7:
                dur *= 0.82
            P(
                who,
                pitch,
                t - (0.006 if who == "harp" else 0.049),
                max(dur + 0.132, 1.3 if who == "harp" else 0.19),
                v,
                0.06,
            )
            if phrase == 2 or force >= 4 or i == 9 and bar < 4:
                P(
                    "strings" if who != "strings" else "pipe",
                    pitch + 12 if pitch < 64 else pitch,
                    t - 0.027,
                    dur + 0.18,
                    0.275,
                    -0.24,
                )
            if who == "harp":
                P("harp", pitch + 12, t + 0.019, 1.45, 0.45, 0.26)
            if i == 0 and k % 2 == 1:
                P("pipe", pitch + 12 if pitch < 62 else pitch, t - 0.039, dur + 0.116, 0.53, -0.22)
            if i == 8 and phrase != 1:
                P("pipe", pitch + 12 if pitch < 65 else pitch, t - 0.025, dur + 0.12, 0.52, 0.24)
        if k in (3, 7) or phrase == 2 and k % 2:
            for j, o in enumerate([3, 2, 1]):
                P("harp", root + triad[o] + 12, at + span - beat * (1.5 - j * 0.5), 1.6, 0.44, 0.31)
        if i == 10:
            pad(a, root + 24, at - 0.13, span + 0.26, 0.265, 0.32)
            for j in [0, 0.75, 1.5, 3] if k % 2 == 0 else [0, 1.5, 2, 3.5]:
                drum_hit(a, at + beat * j, 0.48 if not j else 0.28, int(j in (0.75, 1.5, 3.5)), 0.09)
            if k % 2 == 0:
                P("bell", -11, at + 0.008, 2.34, 0.45, -0.2)
        if i == 4:
            drum_hit(a, at, 0.29)
            drum_hit(a, at + beat * 2.5, 0.24, 1, -0.15)
            pad(a, root + 24, at - 0.21, span + 0.72, 0.21, -0.3)
        if i == 8:
            for j in [0, 0.75, 1, 2, 2.75, 3]:
                drum_hit(a, at + j * beat, 0.18 if j % 2 == 0 else 0.105, int(j % 2 != 0))
        if i == 3:
            for j in [0, 1.5, 3]:
                drum_hit(a, at + j * beat, 0.235 if not j else 0.14, int(j != 0))
                P("anvil", -9, at + j * beat, 0.55, 0.12 if j else 0.22, -0.35)
        if force > 0:
            P("soft" if force < 3 else "bass", -2, at, 1.31, 0.19 + 0.085 * force)
        if force >= 3:
            for j in (1.5, 2, 3.5):
                P(
                    "skin" if j != 2 else "bass",
                    -6,
                    at + beat * j,
                    0.62,
                    0.35 if j == 2 else 0.275,
                    0.15,
                )
            if k % 4 == 0:
                P("cym", -5, at, 2.68, 0.29, -0.33)
        if force >= 4:
            if k % 2 == 0:
                P("gong", -7, at, 2.7, 0.39)
            P("horn", root + triad[2], at + 0.06, span + 0.12, 0.34, 0.45)
        if i in (6, 7) and k in (0, 4):
            P("bell", tonic - 60, at + 0.014, 2.6, 0.24, 0.18)
        if i in (5, 9) and k == 0:
            P("chimes", -3, at + 0.018, 1.8, 0.115, 0.42)
        if i >= 9 or bar >= 8:
            continue
        # Combat accompaniment follows the same harmony each eight bars.
        figures = [
            (0, 3, 6, 9, 11),
            (0, 2, 3, 6),
            (0, 1, 3, 4),
            (0, 1, 2, 4, 6, 7),
            (0, 3, 4, 7),
            (0, 2, 5),
            (0, 4, 6),
            (0, 3, 5),
            (0, 1, 3, 4, 5, 7),
        ][i]
        if i == 0:
            Q("pipe", root + 24, at, span * 0.52, 0.35, 0.37)
        if i == 5:
            Q("harp", root + 24, at + 0.075, 1.34, 0.42, -0.29)
        if i in (4, 7):
            pad(b, root + 12, at - 0.12, span + 0.39, 0.15, 0.28)
        if i == 6:
            Q("bell", root - 60, at + 0.012, 1.95, 0.15, 0.32)
        drum_hit(b, at, 0.42)
        drum_hit(b, at + beat * (meter - 0.5), 0.24, 1, 0.22)
        drum_hit(b, at + beat * (meter / 2), 0.32)
        for j in range(2 * meter):
            t = at + beat * j * 0.5
            h = root + triad[[0, 2, 1, 2, 3, 1, 2, 1][j % 8]]
            if j in figures:
                Q(
                    "bow",
                    h - 12 if h > 60 else h,
                    t - 0.015,
                    0.305,
                    0.23 if j % 3 else 0.36,
                    -0.26 + 0.16 * (j % 4),
                )
                if i in (0, 5, 6):
                    Q("harp", h + 12, t + 0.017, 0.77, 0.36, 0.29)
                if i in (3, 8):
                    Q("log", -9, t + 0.008, 0.22, 0.21, -0.15)
            if i in (0, 2, 5, 8) and j % 2:
                Q("tamb", -7, t, 0.23, 0.093, 0.35)
            if j in [3, meter * 2 - 1, meter]:
                Q("skin" if j % 2 else "soft", -5, t, 0.88, 0.51, 0.17)
        if i in (1, 3, 4, 7, 8) and k % 2 == 1:
            Q("horn", root + triad[2], at + span * 0.48, span * 0.48, 0.35, 0.14)
        if k in (3, 7):
            Q("cym", -4, at + span - beat, 0.98, 0.31, -0.22)
    a.save(labels[i], 0.69, 0.15 if i != 10 else 0.166, 0.39 if force < 2 else 0.31)
    if i < 9:
        b.save("surge" + str(i), 0.63, 0.128, 0.21)


def finale():
    a = C.Stage(6, 1993)
    P = a.play
    for at, base in [(0, 46), (0.85, 48), (1.68, 50), (2.57, 57), (3.25, 50)]:
        end = 5.96 - at if at > 3 else 1.29
        for n, offset in enumerate([0, 7, 12, 16, 19]):
            P("harp", base + offset, at + n * 0.059, 1.72, 0.61, 0.14 * n - 0.3)
            P(
                "cello" if not n else "horn" if n < 2 else "strings",
                base + offset,
                at + 0.025 * n,
                end,
                0.52 if n < 2 else 0.28,
                0.36 - 0.17 * n,
            )
        P("bass", -4, at, 1.62, 0.57)
    for t, p in [(0, 62), (0.43, 65), (0.85, 67), (1.25, 69), (1.68, 74), (2.57, 73), (3.25, 74)]:
        P("pipe", p, t, 0.69 if t < 3 else 2.38, 0.68)
    P("cym", -4, 1.68, 2.92, 0.42)
    P("chimes", -2, 3.25, 2.24, 0.22)
    pad(a, 62, 3.05, 2.91, 0.27, -0.12)
    a.save("laurel", 0.78, 0.201, 0.37)


def render():
    for index, name in enumerate(labels):
        arrangement(index)
        print("Composed", name, flush=True)
    finale()


def reserve_drums():
    a = C.Stage(4, 22001, True)
    for j in range(2):
        for k in (0, 1.5, 2, 3.25 if j else 3.5):
            t = j * 2 + k * 0.5
            drum_hit(
                a,
                t,
                0.63 if k == 0 else 0.35 if k == 2 else 0.23,
                int(k % 1 > 0),
                -0.08 if k == 0 else 0.09,
            )
            if k == 0:
                a.play("soft", -4, t, 1.1, 0.65)
        for k in range(8):
            if not j and k in (5, 7):
                continue
            a.play(
                "tamb", -6 + (k % 3), 2 * j + 0.25 * k - 0.006, 0.16, 0.043 if k % 2 else 0.095, 0.36
            )
        for k in [1, 2.75] if j else [1, 3]:
            a.play("log", -7, 2 * j + k * 0.5, 0.29, 0.22, -0.24)
    a.save("s76", 0.43, 0.085, 0.13)


# D minor, a related Aeolian battle ostinato, then a Phrygian brass call.
# Share the opening fifth through all three intensity levels.
RESERVE_THEMES = [
    (
        [50, 46, 53, 48, 50, 43, 45, 50],
        [
            [74, 69, 65],
            [70, 72, 74, 77],
            [76, 72, 69],
            [67, 64],
            [65, 69, 74, 76],
            [77, 79, 74],
            [73, 76, 69],
            [74, 69],
        ],
        "pipe",
        "reed",
    ),
    (
        [50, 48, 46, 45, 50, 53, 48, 45],
        [
            [62, 69, 74, 72],
            [67, 72, 76],
            [77, 74, 70, 65],
            [69, 73, 76, 73],
            [74, 69, 65, 69],
            [72, 77, 76],
            [79, 76, 72, 67],
            [69, 73],
        ],
        "strings",
        "horn",
    ),
    (
        [38, 39, 38, 36, 34, 43, 45, 38],
        [
            [50, 57, 51, 50],
            [51, 58, 55],
            [57, 62, 60, 57],
            [55, 51, 48],
            [53, 58, 57, 53],
            [55, 58, 62],
            [61, 57, 52, 49],
            [50, 57],
        ],
        "horn",
        "cello",
    ),
]


def reserve_theme(k):
    roots, melody, lead, reply = RESERVE_THEMES[k]
    beat = 60 / C.SONGS[k + 10][0]
    span = 4 * beat
    a = C.Stage(16 * span, 6507 + k, True)
    P = a.play
    for i in range(16):
        j = i % 8
        at = i * span
        root = roots[j]
        third = 3 if root in (38, 43, 50) or (k == 2 and root == 36) else 4
        low = root if root <= 43 else root - 12
        mid = low + 12
        P("cello", low, at - 0.05, span + 0.25, 0.55, -0.25)
        P("strings", mid + third + 12, at - 0.14, span + 0.38, 0.21, 0.48)
        P("strings", mid + 7, at - 0.065, span + 0.29, 0.26, -0.36)
        if k == 2 or (k == 0 and i >= 8):
            pad(a, mid + 12, at - 0.06, span + 0.38, 0.21 if k == 2 else 0.10, 0.13)
        if k == 0:
            for n, q in enumerate([0, 7, 12, third + 12, 19, third + 12, 12, 7]):
                if n >= 4 and j in (3, 7):
                    break
                P(
                    "harp",
                    mid + q,
                    at + 0.5 * n * beat + a.rng.uniform(-0.012, 0.012),
                    1.55,
                    0.64 if n == 0 else 0.41,
                    -0.4 + 0.04 * n,
                )
            for n in [0, 2.5]:
                P("bow", low + (7 if n else 0), at + n * beat, 0.45, 0.41, 0.24)
            if j % 2 == 0:
                P("chimes", -5, at, 1.6, 0.11, 0.48)
        else:
            for n, s in enumerate([0, 7, 12, 7, third, 7, 12, 7]):
                if j == 7 and n > 4:
                    break
                if k == 2 and n in (1, 5):
                    continue
                P(
                    "bow",
                    low + s,
                    at + 0.5 * n * beat - 0.01,
                    0.31,
                    0.66 if n in (0, 3, 6) else 0.35,
                    -0.33,
                )
            for p in [0, 1.5, 2.5, 3] if k == 1 else [0, 0.75, 1.5, 2, 3.5]:
                drum_hit(
                    a,
                    at + p * beat,
                    (0.47 if p == 0 else 0.27) * (0.78 if k == 1 else 1),
                    int(p % 1 != 0),
                    0.14,
                )
            if k == 1:
                for n in [0, 1, 3, 4, 5, 7]:
                    P("tamb", -3, at + n * beat * 0.5, 0.23, 0.16 if n % 2 == 0 else 0.11, 0.4)
                P("horn", mid, at + 0.12, span * 0.71, 0.38, 0.25)
            else:
                if j % 2 == 0:
                    P("bell", -10, at, 2.29, 0.43, -0.37)
                if j in (0, 4):
                    P("gong", -4, at, 2.75, 0.56, 0.12)
                P("horn", low + 7, at, span * 0.7, 0.45, -0.28)
                P("anvil", -11, at + beat * 1.5, 0.56, 0.18, 0.37)
                if j in (3, 7):
                    P("cym", -6, at + beat * 3.5, 1.95, 0.38, 0.27)
        notes = melody[j]
        starts = {2: [0, 2.5], 3: [0, 1.5, 2.5], 4: ([0, 1.5, 2, 3] if k == 1 else [0, 1, 1.5, 2.5])}[
            len(notes)
        ]
        for n, note in enumerate(notes):
            who = reply if i >= 8 and j < 6 else lead
            pitch = note
            if who in ("horn", "cello") and pitch > 62:
                pitch -= 12
            if who == "reed" and pitch > 72:
                pitch -= 12
            pos = at + starts[n] * beat
            dur = ((starts + [4])[n + 1] - starts[n]) * beat
            P(who, pitch, pos - 0.046, dur + 0.125, 0.81 if n == 0 else 0.7, 0.02)
            if k == 2 or (i >= 8 and j >= 4):
                P("strings", note + 12 if k == 2 else note, pos - 0.06, dur + 0.19, 0.37, 0.3)
        if j % 2 == 1:
            for n, skip in enumerate([7, 12, third + 12]):
                P(
                    "harp" if k != 2 else "bow",
                    mid + skip,
                    at + (2.5 + 0.5 * n) * beat,
                    1.15 if k != 2 else 0.36,
                    0.47,
                    0.35,
                )
        if i == 15:
            P("chimes", -7, at + beat * 3, 1.5, 0.18, 0.27)
    a.save("m" + str(k + 1), 0.69, 0.15, 0.33)
