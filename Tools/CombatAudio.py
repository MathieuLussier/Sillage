"""Original foley for the live combat cues. Synthesis runs offline at 32 kHz.
The only recordings used here are Chamber's existing CC0 percussion and instruments.
"""
import numpy as np
from Chamber import RATE, Stage

WARN, FALL, END = 225, 240, 255
CUES = (set(range(53, 69)) | set(range(119, 167)) | set(range(171, 179))
        | set(range(190, 212)) | set(range(WARN, END))
        | {43, 44, 50, 51, 52, 75, 76, 77, 78, 215, 217})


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


def weapon(a, h, take):
    m = (.91, 1.05, 1.12, .98)[take]
    if h == 0:  # longsword, one broad rush and a brief steel edge
        a.sweep(0, .213, [370, 2350, 1140, 360], 585, 1, peak=.35)
        a.sweep(.043, .134, [4270, 1280], 873, .42, .24)
        a.play('anvil', -8+take, .061, .18, .162)
        a.resonance(.059,.27,[846*m,791*m],.17)
    elif h == 1:  # heavy axe haft and shale
        a.sweep(0,.207,[340,1270,160],512,1.12)
        a.slam(.066,64*m,.8)
        a.chips(.062,.195,16,684,.88)
        a.play('log',-8+take,.079,.14,.35)
    elif h == 2:  # string snap followed by a feathered shaft
        for k in range(1,10):
            a.resonance(.007,.267/k**.32,np.array([196,181,178,175])*k*m,.29/k**.47)
        a.play('clave',-7,.002,.09,.31)
        a.noise(.003,.037,2560,1430,.95,attack=.023,decay=.96)
        a.sweep(.021,.204,[5300,2640,990],610,.45,.31,.15)
    elif h == 3:  # two opposite arcs
        for j in (0,1):
            a.sweep(j*.053,.231,[372,1800+j*380,585],445,.72,.39*(-1)**j)
            a.resonance(.009+j*.052,.39,np.array([261,520+j*135,330])*m,.41,.4*(-1)**j,.029)
    elif h == 4:  # hammer blow, bell bloom, embers
        a.sweep(0,.142,[365,1720,240],473,1.02,peak=.28)
        a.slam(.041,75*m,1.16)
        a.play('bell',-7+take*.55,.047,.414,.59)
        a.play('bar',-11,.043,.132,.29)
        a.chips(.047,.217,21,2190,.47,.23)
    elif h == 5:  # twin edges, staggered
        for j in (0,1):
            at = .006+j*.092*m
            pan = .29*(-1)**j
            a.sweep(at,.123,[820,2950,616],993,1,pan,.24)
            a.noise(at+.022,.042,644,415,1.1,pan,.06,.89)
            a.play('tamb',-10+take,at,.105,.21,pan)
    elif h == 6:
        a.sweep(0,.279,[2230,4810,1450],820,.62)
        a.chips(.014,.163,19,2580*m,.86,1.21)
        a.chips(.027,.124,7,1140,.6)
    elif h == 7:  # scythe draws air inward
        a.sweep(.002,.298,[531,440,1870,370],410,1,peak=.63)
        a.throat(.012,.246,[175,209,78],.72,.97,.35)
        a.play('scrape',-8+take,.084,.24,.47)
    else:
        for j in range(4):
            a.play('clave',-8+take+j*3,.006+.026*j,.096,.63/(1+.3*j))
        a.chips(.002,.157,11,815,.66)
        a.sweep(.015,.329,[1430,430,227],263,.88)
        a.throat(.027,.304,[77,146,65],.61,.9,.4)


def ability(a, h, shift):
    # Powers open wide, techniques are terse. Preserve the weapon's material.
    weapon(a, h, 2 if shift else 0)
    dur = .41 if shift else .83
    at = .04 if shift else .106
    a.slam(at, 86 if shift else 59, .69)
    if h in (0, 5):
        for j in range(2 if shift else 4):
            pan = (-1)**j*.52
            a.sweep(at+j*.15,.23,[455,3090 if h==0 else 1530,480],757,.92,pan)
        if h==5:a.throat(.043,dur*.78,[108,174,133,71],.9,.83,1)
        else:a.play('anvil',-5,.103,dur,.24)
    elif h==1:
        a.chips(at,dur,36,713,1.22)
        for j in range(2 if shift else 4):
            a.slam(.127+j*.121,76-j*8,.91)
    elif h==2:
        for j in range(4 if shift else 11):
            a.sweep(at+j*.057,.15,[4500,1390,785],532,.75,a.rng.uniform(-.62,.62),.31)
        a.chips(at,dur,29,1605,.97,.36)
    elif h in (3, 4):
        a.sweep(.058,dur,[351,1090,3120],892,.84)
        for j, note in enumerate((57,64,69,76) if h==3 else (50,57,62,66)):
            a.play('harp' if h==3 else 'strings',note,.075+j*dur*.17,dur,.61,.32*(-1)**j)
        if h==4:a.play('bell',-3,.138,dur*1.35,.46)
    elif h==6:
        a.sweep(.066,dur,[670,3510,1230],734,1)
        a.chips(at,dur,41,3030,.92,1.24)
    elif h==7:
        a.throat(at,dur,[331,273,372,125,67],1.11,.53,.72)
        a.sweep(at,dur,[1770,630,234],430,.91,peak=.79)
    else:
        for j in range(3):
            a.throat(at+.087*j,dur*.77,[151+j*27,78,209,52],.84-j*.08,.87,.64,.44*(j-1))
        a.chips(at,dur*.75,29,708,1.02)


def render(i):
    assert i in CUES
    dur = .49 if 119<=i<179 else .74 if i>=WARN or 53<=i<=68 else 1.54
    a = Scene(dur, 120001+i)
    rms, room = .097, .18
    if 53<=i<=68 or i>=WARN:
        creature(a, (i-53)%8 if i<WARN else 8+(i-WARN)%15, 61<=i<=68 or i>=FALL)
        rms, room = .093, .146
    elif 119<=i<155:
        h, take = divmod(i-119,4)
        weapon(a,h,take)
        rms, room = (.089 if h in (5,6) else .106), .117
    elif 155<=i<167 or 175<=i<179:
        crit = 163<=i<167
        heavy = i>=175 or crit
        a.slam(.003, (68 if heavy else 91)+i%4*6, 1.02)
        a.sweep(.008,.176,[974,515,116],454,1)
        a.chips(.004,.105,17 if heavy else 9,1840 if crit else 889,.88,.53)
        if crit:a.play('bar',-7,.003,.236,.32)
        if i>=175:a.throat(.017,.287,[151,107,83],.94,.62,.96)
        if 159<=i<163:a.play('clave',-5,.051,.13,.6)
        rms,room = (.119 if heavy else .109),.087
    elif 171<=i<175:
        # Coin into crystal, an ascending pair leaving room for the impact.
        a.chips(.003,.128,7,1860,.49)
        for j, hz in enumerate((988,1482,1976)):
            t = .031+j*.068
            a.resonance(t,.31,[hz,hz*1.002],.39-.06*j,.24*(-1)**j)
            a.resonance(t,.15,[hz*2.71],.095)
        rms = .089
    elif 194<=i<212:
        ability(a,(i-194)%9,i>=203)
        rms,room = (.079 if i>=203 else .091),.247
    elif i in (43,50,51,52):
        a.slam(.042,72,.92)
        if i==50:a.sweep(0,.73,[374,3620,922],1420,1.2,peak=.15)
        if i==52:a.throat(.019,.67,[107,249,68],.84,.9,.91)
        if i in (43,51):a.chips(.015,.41,39,2750,1.24,1.26)
        a.sweep(.014,.53,[2370,990,480],583,.82)
        if i==51:a.play('chimes',-6,.022,.81,.75)
    elif i in (215,217) or 190<=i<=193:
        creature(a,23+i-190 if i<215 else 27,False)
        a.slam(.023,69,.65)
        if i==217:a.play('horn',41,.026,.93,.53)
        room=.31
    else:
        # Card offer, drowned bell, encounter, success and loss.
        sequence={44:(62,65,69),75:(50,62),76:(45,52),77:(57,62,69),78:(53,50,45)}[i]
        a.sweep(.001,.58,[350,1630,536],571,.56)
        a.play('soft',-4,.04,.52,.49)
        for j,n in enumerate(sequence):
            a.play('harp' if i in (44,77) else 'horn',n,.043+.157*j,.96,.63,.26*(-1)**j)
        if i in (44,77):a.chips(.11,.46,27,2750,.24)
        if i==75:a.play('bell',-12,.02,1.38,.73)
        if i==78:a.play('cello',38,.011,1.14,.73)
        room=.38
    return a.save(f's{i-5}', .71, rms, room)
