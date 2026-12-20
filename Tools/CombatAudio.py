"""Offline combat cues at 32 kHz. Hero and enemy cues use approved stereo mixes.
"""
import wave

import Chamber
import numpy as np
from Chamber import RATE, Stage

WARN, FALL, END = 225, 240, 291
# Keep the existing indices (including the shared pulse and heavy footstep).
# Only the 11 formerly shared calls and 16 defeats need new files.
BOSSES = ('Foe15', 'Foe16', 'Foe17', 'Foe18', 'Regent',
          'Foe16Thorn', 'Foe16Glass', 'Foe17Root', 'Foe17Frost', 'Foe18Burrow', 'Foe18Mirror',
          'Foe19', 'Foe21', 'Foe22', 'Foe23', 'Foe24')
BESTIARY = {187: ('RegentPhase', 92160)}
for start, names, frames in (
        (53, [f'Breed{i}' for i in range(1, 9)], 23680),
        (WARN, [f'Foe{i}' for i in range(15)], 23680)):
    for index, name in enumerate(names):
        BESTIARY[start + index] = (name + 'Warn', frames)
        BESTIARY[start + len(names) + index] = (name + 'Fall', frames)
for index, name in enumerate(BOSSES):
    cue = 190 + index if index < 4 else 217 if index == 4 else 255 + index - 5
    BESTIARY[cue] = (name + 'Warn', 49280)
    BESTIARY[266 + index] = (name + 'Fall', 49280)

# Dedicated sounds for events that shared a take with pets, frost, critical
# hits or weapon preparation. Keep four variations for rotating families.
CONTACTS = {282: ('Impact', 0), 283: ('Block', 0), 284: ('Break', 0), 285: ('Dash', 0)}
for first, name in [(163, 'Critical'), (171, 'Shards'), (175, 'Hurt'), (183, 'Heal')]:
    for variation in range(4):
        CONTACTS[first + variation] = (name, variation)

# One contact per step. Animation drives the cadence and the mixer varies pitch.
# (name, frames, peak in PCM units) from the level-matched listening session.
ACTIONS = {
    219: ('Path', 50560, 26066), 220: ('Grass', 50560, 25767),
    221: ('Stone', 50560, 26066), 222: ('Water', 50560, 26066),
    218: ('Bones', 50560, 26066), 223: ('Creature', 50560, 22965),
    224: ('Summon', 50560, 26066), 216: ('Stomp', 50560, 26066),
    43: ('Frost', 49280, 24326), 50: ('Steam', 49280, 19323),
    51: ('Prison', 49280, 25767), 52: ('Soul', 49280, 24047),
    213: ('Alarm', 50560, 25767), 214: ('Reinforcements', 50560, 18242),
    48: ('Entrance', 92160, 25767), 188: ('Revive', 50560, 22442),
}

# Keep zone transitions separate from discoveries.
# Repeated preparations and pet attacks use four timbral variations.
ECHOES = {
    290: ('PetEnd', 15680, 22702, 0), 215: ('Pulse', 49280, 26066, 0),
    287: ('Spark', 33280, 18242, 0), 288: ('Chain', 33280, 20468, 0),
    212: ('Glade', 50560, 24892, 0), 289: ('Discovery', 58880, 24892, 0),
}
for variation in range(4):
    ECHOES[179 + variation] = ('Windup', 33280, 25767, variation)
    ECHOES[155 + variation] = ('PetStrike', 15680, 26066, variation)

# Full-length mixes at production gain. The mixer selects each variant
# independently, so keep the four slots intact, including their tails.
RESERVE = {
    9: ('Level', 58880, 1, 0), 12: ('Storm', 58880, 1, 0),
    25: ('Run', 33280, 1, 0), 29: ('Wave', 92160, 1, 0),
}
for variation in range(4):
    RESERVE[159 + variation] = ('GenericFall', 15680, 4, variation)
    RESERVE[167 + variation] = ('MagicPulse', 33280, 4, variation)

CUES = (set(RESERVE) | set(ECHOES) | set(ACTIONS) | set(BESTIARY) | set(CONTACTS) | set(range(119, 155))
        | set(range(194, 212)))


def contour(t, values):
    return np.interp(t, np.linspace(0, 1, len(values)), values)


def moving_filter(x, curves):
    # Overlap-add, 32 ms windows. Move the resonances through each
    # exhalation without resetting the phase of the glottal pulses.
    n = 1024
    w = np.hanning(n)
    f = np.fft.rfftfreq(n, 1/RATE)
    src = np.pad(x, n//2)
    out = np.zeros_like(src)
    for i in range(0, len(x), n//4):
        band = np.zeros_like(f)
        for points, width, gain in curves:
            freq = contour(i/len(x), points)
            band += gain*np.exp(-.5*((f-freq)/width)**2)
        frame = np.fft.rfft(src[i:i+n]*w)
        out[i:i+n] += w*np.fft.irfft(frame*band*np.minimum(f/82, 1))
    y = out[n//2:-n//2]
    return y/max(y.std(), .00001)


class Scene(Stage):
    def sweep(self, at, dur, centres, width, gain, pan=0, peak=.41):
        t = np.linspace(0, 1, round(RATE*dur))
        x = moving_filter(self.rng.standard_normal(len(t)), [(centres, width, 1)])
        env = np.interp(t, [0, peak, 1], [0, 1, 0])
        self.place(x*env**1.6, at, gain*.31, pan)

    def resonance(self, at, dur, freq, gain, pan=0, attack=.004):
        t = np.arange(round(dur*RATE))/RATE
        phase = np.cumsum(contour(t/dur, freq))/RATE
        self.place(np.sin(2*np.pi*phase)*(1-np.exp(-t/attack))*np.exp(-t*5/dur),
                   at, gain, pan)

    def chips(self, at, dur, count, freq, gain, brightness=1):
        for _ in range(count):
            when = self.rng.uniform(0, 1)
            f = freq*self.rng.uniform(.64, 1.67)
            t = at + dur*when**1.51
            pan = self.rng.uniform(-.53, .53)
            self.noise(t, self.rng.uniform(.009, .052), f, f*.55,
                       gain*(1-.65*when), pan, .035, .95)
            self.resonance(t, .078, (f, f*.91), gain*brightness*.24*(1-when), pan)

    def slam(self, at, root, amp=1):
        self.resonance(at, .23, [root*2.1, root, root*.76, root*.69, root*.69], amp, attack=.001)
        self.noise(at, .075, 680, 505, amp*1.36, attack=.031, decay=.93)
        self.play('bass', -2, at, .28, amp*.8)

    def throat(self, at, dur, pitch, size, rasp, gain, pan=0, vowel=0):
        # Alternating vocal-fold pulses with jitter, changing vowel and
        # turbulent airflow. Each syllable has its own pitch and breath.
        n = round(dur*RATE)
        u = np.linspace(0, 1, n)
        def wobble(rate):
            return contour(u, self.rng.standard_normal(max(2, round(rate*dur))))
        f = contour(u, pitch)*(1+.032*wobble(29)+.062*rasp*wobble(125))
        cycles = np.cumsum(f)/RATE
        q = np.mod(cycles, 1)
        src = np.exp(-.5*((q-.23)/.065)**2)-.52*np.exp(-.5*((q-.48)/.125)**2)
        src *= 1 + rasp*(.42*np.sin(np.pi*cycles)+.26*wobble(63))
        air = self.rng.standard_normal(n)
        src += air*(.051+.31*rasp)*(.71+.29*np.sin(cycles*6.283))
        # Open shout, snarl, hollow moan, nasal laugh, and snort.
        first, second = (
            ([542,772,811,684,534], [1340,1210,1290,1040]),
            ([473,557,522,731,312], [1820,2170,1650,1420]),
            ([370,432,486,394,310], [879,902,935,630]),
            ([362,678,566,493,405], [1960,1740,1550,1640]),
            ([315,286,357,520,388], [1360,982,1210,1260])
        )[vowel]
        resonances = [([217, 272, 260], 172, .26),
                      (first, 101, 1.0),
                      (second, 158, .87),
                      ([2350, 2690, 2180], 232, .54)]
        y = moving_filter(src, [(np.array(c)*size, w*size, amp) for c,w,amp in resonances])
        breath = moving_filter(air, [([2190, 1220, 570], 740, 1)])
        attack = np.minimum(u/.105, 1)
        body = attack*np.minimum((1-u)*2.2, 1)**1.2
        x = body*y + breath*(.21+.59*rasp)*np.sin(np.pi*u)**.46*(1-body*.62)
        self.place(x*(1+.17*wobble(44)+.19*rasp*wobble(16)), at, gain*.32, pan)


def creature(a, species, falling):
    # Fen 0..7, expedition 8..22, then captains.
    r = a.rng
    if species in (0, 8, 9, 10, 19):
        a.chips(.008, .27 if falling else .164, 17, 990, 1.05, .47)
        for j in range(5):
            a.play('clave', r.uniform(-11, 3), .002+.021*j**1.4, .087, .34/(1+j*.32))
    if species == 2:  # swarm, several asynchronous wingbeats
        for j in range(5):
            t = np.arange(int(.44*RATE))/RATE
            f = contour(t/.44, [198, 218, 93 if falling else 187])*r.uniform(.76, 1.24)
            x = np.sin(np.cumsum(f)*2*np.pi/RATE)
            x *= (.46+r.random(len(t))*.54)*(1+.54*np.sin(t*(38+9*j)))
            a.place(np.tanh(2*x)*np.sin(np.pi*t/.44), j*.017, .115, -.48+j*.24)
        a.sweep(.009, .43, [3300, 1470, 2430], 630, .55)
    elif species in (0, 8, 9, 10):
        a.sweep(.013, .27, [2640, 1350, 450], 820, .66, peak=.22)
        a.throat(.025, .23, [154, 104, 68], .87, 1, .37, vowel=4)
    elif species in (5, 18, 19) and not falling:  # crooked, breathy laugh
        for j, (t, hz) in enumerate(((.011, 341), (.169, 298), (.312, 203))):
            if species==18 and j==2:break
            ratio = {5:1.04,18:.73,19:.94}[species]
            a.sweep(t, .091, [1960, 1240], 712, .46, peak=.12)
            a.throat(t+.017, (.127,.104,.196)[j], np.array([hz*1.13,hz,hz*.87,hz*.58])*ratio,
                     1.11*ratio, .39, 1-.16*j, vowel=3 if species!=18 else 0)
        a.sweep(.318 if species==18 else .487,.176,[2170,870],768,.31)
    elif species in (14, 26):
        for t, hz in ((.005, 810), (.107, 660)):
            a.throat(t, .099, [hz, hz*1.66, hz*.66], 1.66, .38, .59)
        a.sweep(.035, .19, [2740, 4380, 2150], 865, .55)
    else:
        # The scale of the tract is independent of the fundamental.
        hz, size, rasp = (
            (95,.72,.84), (81,.68,1), (220,.76,.7), (57,.58,.89),
            (329,1.07,.13), (253,1.25,.76), (101,.93,.99), (143,.85,.97),
            (138,.97,.9), (175,.96,.6), (147,1.1,.41), (103,.95,1),
            (177,.82,1), (123,.79,.58), (780,1.45,.77), (92,.96,.66),
            (160,.98,.5), (170,1,.4), (233,1.24,.83), (296,1.13,.43),
            (87,.73,.86), (146,.88,.61), (118,.77,.63), (94,.78,1),
            (64,.56,.95), (424,1.2,.19), (340,1.3,.88), (71,.65,.84)
        )[species]
        hz *= r.uniform(.92, 1.08)
        dur = .72 if species>=23 else .32 if falling else r.uniform(.33,.51)
        if species in (4, 25):dur += .17
        if species in (7, 12) and not falling:
            a.throat(.004,.16,[102,264,178,114],size,1,.84,vowel=1)
            dur = .33
        if species == 6:
            for j in range(4):
                a.throat(.008+j*.071,.087,[168,95,76],.74,.95,.96-.14*j,vowel=4)
        else:
            arc = ([1.41, 1.22, .88, .6, .46] if falling else
                   ([.96,1.46,1.32,.74], [1.11,1.06,1.25,1.13,.92,.76],
                    [.84,1.31,1.26,1.19,1.41,.79], [1.35,1.12,1.07,.71])[species%4])
            start = .153 if species in (7, 12) and not falling else .024
            vowel = (4,4,1,2,0,3,4,1,2,2,2,1,0,0,3,4,0,3,3,1,2,4,2,0,2,1,1,4)[species]
            a.throat(start, dur, np.array(arc)*hz, size, rasp, 1, vowel=vowel)
            a.sweep(.004, .17, [1900, 520], 647, .39, peak=.23)
            if species in (1,7,11,12,15,20,23,24,27):
                a.sweep(start+dur*.58,dur*.56,[980,570,1610],546,.62,peak=.32)
        if species in (3, 24):
            a.chips(.044,.35,18,440,.9)
            a.play('log',-9,.045,.34,.35)
        if species in (1, 3, 11, 23, 24, 27):
            a.throat(.05, dur, np.array([1,1.31,.72,.51])*hz*.67, size*.91, 1, .63, -.13, 2)
    if falling:
        a.slam(.034, 83, .49)
        a.noise(.096, .213, 590, 430, .32, attack=.14)
    else:
        a.noise(0, .092, 1320, 948, .4, attack=.06)


# Pilot order in Flight.cpp. One 1.25 s slot per audition take, at -32 LUFS.
WEAPONS = ('Sword', 'Axe', 'Bow', 'Staff', 'Hammer', 'Twins', 'Ice', 'Scythe', 'Bone')


def approved_cue(i):
    target = .80 * 32767
    if i in ECHOES:
        name, slot, target, take = ECHOES[i]
        folder, counts = 'EchoTakes', (1,)
    elif i in ACTIONS:
        name, slot, target = ACTIONS[i]
        folder, take, counts = 'ActionTakes', 0, (1,)
    elif i in CONTACTS:
        name, take = CONTACTS[i]
        folder, slot, counts = 'ContactTakes', 49280, (1,)
    elif i in BESTIARY:
        name, slot = BESTIARY[i]
        folder, take, counts = 'BestiaryTakes', 0, (1,)
    elif i < 155:
        hero, take = divmod(i - 119, 4)
        folder, name, slot, counts = 'WeaponTakes', WEAPONS[hero], RATE * 5 // 4, (1, 2, 4)
    else:
        # PowerCast, then PowerWave and the necromancer's BoneBurst.
        hero, take = (i - 194) % 9, 0
        suffix = 'Power' if i < 203 else 'Skill'
        folder, name, slot, counts = 'AbilityTakes', WEAPONS[hero] + suffix, RATE * 154 // 100, (1,)
    path = Chamber.ROOT / 'Art' / folder / (name + '.wav')
    with wave.open(str(path), 'rb') as w:
        count, rest = divmod(w.getnframes(), slot)
        if (w.getframerate(), w.getsampwidth(), w.getnchannels()) != (RATE, 2, 2) or rest or count not in counts:
            raise ValueError(f'Invalid audio master: {path}')
        w.setpos((take % count) * slot)
        x = np.frombuffer(w.readframes(slot), '<i2').reshape(slot, 2).astype(float)

    # Remove player spacing, retaining the lead-in and the bell/reverb tails.
    env = np.max(np.abs(x), axis=1)
    peak = env.max()
    if not peak:
        raise ValueError(f'Empty audio cue: {path}, take {take}')
    # Give even slowly rising creature calls an audible first frame.
    onset = .04 if i in BESTIARY or i in CONTACTS or i in ACTIONS or i in ECHOES else .025
    start = max(0, np.argmax(env > peak * onset) - RATE // 250)
    end = min(slot, slot - np.argmax(env[::-1] > peak * .002) + RATE // 40)
    x = x[start:end]
    # Keep take zero intact. With fewer than four recordings, vary brightness
    # slightly rather than duplicating the random pitch drift in FOrchestre.
    colour = (0, -.14, .12, -.07)[take // count]
    if colour:
        body = (x[2:] + 2*x[1:-1] + x[:-2]) * .25
        x[1:-1] += colour * (x[1:-1] - body)
    x[:32] *= np.linspace(0, 1, 32)[:, None]
    x[-640:] *= np.linspace(1, 0, 640)[:, None]
    x *= min(5.4, target / np.max(np.abs(x)))
    raw = np.rint(x).astype('<i2')
    raw.tofile(Chamber.SCORE / f's{i-5}.pcm')
    return raw


def render(i):
    assert i in CUES
    if i not in RESERVE:
        return approved_cue(i)
    name, frames, count, take = RESERVE[i]
    path = Chamber.ROOT / 'Art' / 'ReserveTakes' / (name + '.wav')
    with wave.open(str(path), 'rb') as w:
        if (w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()) != (RATE, 2, 2, frames * count):
            raise ValueError(f'Invalid audio master: {path}')
        w.setpos(take * frames)
        raw = np.frombuffer(w.readframes(frames), '<i2').reshape(frames, 2)
    raw.tofile(Chamber.SCORE / f's{i if i < 20 else i-5}.pcm')
    return raw
