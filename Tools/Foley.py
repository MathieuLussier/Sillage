"""Original stereo foley for the Gloamfen. No recordings, services or runtime DSP dependencies."""
from pathlib import Path
import numpy as np

RATE = 32000
DEST = Path(__file__).resolve().parents[1] / "Content" / "Score"
START, END = 119, 225


class Take:
    def __init__(self, seed, length):
        self.rng = np.random.default_rng(seed + 3123)
        self.bus = np.zeros((round(length * RATE), 2))

    def strike(self, at, freq, decay, gain, attack=.001, noise=0, fall=0, pan=0):
        i = round(at * RATE)
        buf = self.bus[i:i+round((decay*7+attack)*RATE)]
        n = len(buf)
        if not n:
            return
        t = np.arange(n) / RATE
        f = self.rng.uniform(.976,1.024) * freq
        if noise:
            # Band-pass the excitation, not the whole mix. Air and solid resonances decay separately.
            size = 1 << (n-1).bit_length()
            bins = np.fft.rfftfreq(size, 1/RATE)
            spec = np.fft.rfft(self.rng.standard_normal(size))
            spec *= np.exp(-.5*((bins-f)/noise)**2) * np.minimum(1, bins/90)
            x = np.fft.irfft(spec)[:n]
            x /= max(.001,x.std())*1.85
        else:
            x = np.sin(2*np.pi*(f*t + fall*.023*(1-np.exp(-t/.023))))
        x *= gain * np.exp(-t/decay) * (1-np.exp(-t/attack))
        buf[:,0] += x*(1-pan)
        buf[:,1] += x*(1+pan)

    def wood(self, at, base, gain=1):
        s = self.strike
        s(at,base,.035,gain,.0006,fall=base*.55)
        s(at+.002,base*2.28,.026,gain*.56)
        s(at,base*5.4,.023,gain*.7,.0005,base*2.1)
        s(at+.004,base*.62,.046,gain*.36)

    def air(self, at, base, length, gain):
        for j, f in enumerate((.39,.9,1.48,.64)):
            self.strike(at+length*j*.27,base*f,length*.26,gain*(.75 if j==2 else 1),
                        length*.105,base*f*.53)

    def ring(self, at, f, decay, gain):
        for k,v in enumerate((1,1.52,2.11,3.76,5.31)):
            self.strike(at,f*v,decay/(1+k*.7),gain/(1+k*.46),.003)

    def weapon(self, hero, at, gain):
        s, w = self.strike, self.wood
        if hero==0:  # edge of a broad sword
            self.air(at,1680,.185,gain)
            self.ring(at+.071,610,.075,.36*gain)
            s(at+.07,2950,.038,.51*gain,.007,865)
        elif hero==1:  # stone and splintering haft
            self.air(at,560,.21,gain)
            w(at+.083,91,gain*1.5)
            for i in range(6):
                w(at+.093+i*.012,self.rng.uniform(193,375),gain*.21)
        elif hero==2:  # bow limb, wrapped string and feathers
            w(at,269,gain*.76)
            for n in range(1,6):
                s(at,159*n,.064/n**.5,gain*.49/n,.001,fall=13*n)
            self.air(at+.008,2100,.12,gain*.4)
        elif hero==3:  # folding silk, low twin resonance
            self.air(at,850,.26,gain)
            for f in (231,238,350,459):
                s(at+.021,f,.105,gain*.36,.023)
        elif hero==4:
            w(at+.041,127,gain)
            self.ring(at+.043,316,.148,gain*.38)
            self.air(at,640,.17,gain*.61)
        elif hero==5:  # a narrow leading edge, then the wider turning blade
            self.air(at,1900,.111,.68*gain)
            f=self.rng.uniform(785,970)
            for j,k in enumerate((1,1.402,2.237,3.1,4.361)):
                s(at+.049,f*k,.053/(1+.26*j),gain*.27/(1+.2*j),.0015)
            s(at+.038,130,.023,.42*gain,.001,74)
            s(at+.032,2700,.045,.37*gain,.005,1330)
            self.air(at+.084,2880,.128,gain*.5)
        elif hero==6:
            self.air(at,2670,.18,gain*.59)
            for i in range(8):
                t = at+self.rng.uniform(.01,.124)
                s(t,self.rng.uniform(760,2850),.021,gain*.32,.0004)
                s(t,2250,.009,gain*.47,.0004,960)
        elif hero==7:
            self.air(at,440,.253,gain)
            s(at+.068,1850,.063,gain*.47,.012,410)
            self.ring(at+.074,212,.105,gain*.24)
        else:
            for j in range(4):
                w(at+j*.027,self.rng.uniform(328,546),gain*(.65-j*.107))
            s(at+.013,245,.12,gain*.61,.023,115)

    def finish(self, peak, space):
        b = self.bus
        b -= b.mean(axis=0)
        for k, secs in enumerate((.019,.033,.047,.069,.108,.162)):
            d = round(secs*RATE)
            b[d:, k%2] += b[:-d, 1-k%2] * space * .78**k
        b *= np.minimum(1,np.arange(len(b))[::-1,None]/1152)
        b *= np.minimum(1,np.arange(len(b))[:,None]/24)
        b = np.tanh(b*(1.28/max(np.max(abs(b)),1e-6)))
        return (b*(peak*32767)).astype("<i2")


def render(i):
    if not START <= i < END:
        raise ValueError(i)
    family, variant = divmod(i-START,4)
    a = Take(i, .47 if i<187 else 2.65 if i==187 else 16 if i==189 else 1.58)
    s, w = a.strike, a.wood
    if i<187:
        if family<9:
            a.weapon(family,0,1)
        elif family==9:
            w(.002,116+variant*21)
            s(.001,645,.034,.92,.0006,450)
            s(.003,3160,.013,.33,.0005,1200)
        elif family==10:
            for j in range(7):
                w(a.rng.uniform(.015,.21),a.rng.uniform(180,397),.32)
            s(0,269,.1,.75,.011,105)
            w(.035,83)
        elif family==11:
            w(.013,88,1.6)
            s(.009,1680,.043,.64,.001,770)
            a.ring(.011,558,.08,.39)
        elif family==12:
            a.air(0,690,.18,.7)
            s(.026,176,.08,.52,.012,62)
        elif family==13:
            # Two metal contacts and a lighter after-ring.
            for j in range(3):
                t=(.001,.044,.099)[j]
                a.ring(t,1285+j*233,.051,.46/(1+j))
                s(t,3770,.019,.59/(1+j),.001,1250)
        elif family==14:
            w(.002,77,1.3)
            s(.012,317,.1,1,.022,125)
            s(.008,885,.037,.51,.002,580)
        elif family==15:
            a.air(.003,1070,.19,.78)
            s(.052,380,.078,.6,.007,187)
        else:
            a.air(.024,540,.24,.46)
            for j,f in enumerate((220,330,440)):
                s(.027*j,f,.1,.32,.041)
        return a.finish(.78,.17)
    if i==187:
        # Four breath pulses through voiced vowel formants, followed by a long cavern echo.
        for j,at in enumerate((.095,.395,.639,1.071)):
            n = int(RATE*(.225,.193,.30,.68)[j])
            t = np.arange(n)/RATE
            f = (106,119,101,92)[j]*(1.16-.37*np.minimum(1,t/.22)+.044*np.sin(155*t)+.023*np.sin(t*233))
            ph = np.cumsum(f)/RATE
            vowel = sum(np.sin(2*np.pi*ph*k)*(.65*np.exp(-((k*f-635)/144)**2)+
                        .49*np.exp(-((k*f-1090)/155)**2)+.14*np.exp(-((k*f-2370)/265)**2)+1/k) for k in range(1,31))
            env = np.sin(np.linspace(0,np.pi,n))**.75*np.exp(-t*3)
            start = round(RATE*at)
            a.bus[start:start+n] += (env*vowel*(.75+.28*np.sin(ph*3.14)))[:,None]
            s(at-.062,726,.089,1.47,.021,466)
            s(at-.069,2320,.067,.73,.024,850)
            s(at+.09,397,.116,.94,.018,210)
            s(at,665,.103,.61,.008,316)
            w(at+.036,53,.84)
        s(.014,69,.6,1.1,.03,34)
        for d in (2113,7103,13727):
            a.bus[d:] += .31*a.bus[:-d,::-1]
    elif i==189:
        # Eight bars in D minor. Leave a breath before the loop seam.
        for bar,root in enumerate((73.42,73.42,87.31,65.41,73.42,58.27,55,69.3)):
            t=bar*2
            for j in (0,.75,1,1.5,1.75):
                w(t+j,56 if j==0 else 97,.82 if j in (0,1.5) else .41)
                s(t+j,420,.07,.2,.003,224)
            for k,f in enumerate((root,root*1.5,root*2,root*3,root*4)):
                s(t,f,.94,.54/(1+k*.33),.135,pan=.23*(-1)**k)
            for j in range(4):
                s(t+j*.5,root*(2,3,4,3)[j],.23,.29,.042,pan=.27*(-1)**j)
                s(t+j*.5,995,.11,.081,.031,230)
        return a.finish(.69,.26)
    elif 190<=i<=193:
        h=(5,1,7,8)[i-190]
        a.weapon(h,0,.82)
        for j in range(2+(i%2)):
            s(.097*j,(141,92,209,268)[i-190],.23,.94,.023,44)
        s(.09,517,.23,.4,.032,218)
    elif 194<=i<=211:
        shift,h=divmod(i-194,9)
        base=(147,82,196,220,131,98,294,110,73)[h]
        for j in range(2 if shift else 3):
            t=j*(.086 if shift else .142)
            a.weapon(h,t,1-.21*j)
            s(t,base*(1,1.5,2)[j],.28,.49,.05)
        if shift:
            a.air(0,1730,.32,.83)
        else:
            w(.034,67,.8)
    elif i in (213,214,215,216,217):
        # Threat, summons, spell impact, heavy guard and the order to advance.
        base=(164.81,98,73.42,65.41,110)[i-213]
        for j,partial in enumerate((1,2,3,4,6,7,8)):
            s(.003,base*partial,.22,.65/(j+1)**.65,.031,fall=base*partial*.038)
        s(.03,360,.19,.72,.021,160)
        s(.012,1350,.088,.49,.007,710)
        if i in (213,214,217):
            a.ring(.018,base*3,.26,.51)
            a.ring(.034,base*3.02,.26,.31)
        if i in (214,217):
            w(.001,81,.75)
            for k in range(3):
                s(.192,base*(k+1)*1.5,.245,.32/(1+k),.051)
        if i in (215,216):
            for j in range(8):
                s(.09+j*.028,a.rng.uniform(480,2800),.021,.24,.002,635)
    elif 218<=i<=224:
        # Fragments, dry soil, boards, stone, shallows, claw and a small skeleton.
        material=i-218
        grain=(1030,2320,850,1730,2750,520,1380)[material]
        s(0,146,.029,.62,.002,74)
        s(.003,grain,.036,.46,.002,grain*.71)
        if material in (0,6):
            for at,base in ((.002,760),(.021,485),(.064,660)):
                s(at,base,.016,.36,.001,100)
                s(at,base*2.11,.009,.16,.001)
        if material in (2,3):
            w(.003,113 if material==2 else 210,.51)
            s(.056,grain,.021,.33,.002,675)
        if material==4:
            a.air(.014,1870,.16,.49)
        for j in range(11):
            s(a.rng.uniform(.01,.095),grain*a.rng.uniform(.62,1.47),.008,.36,.0006,grain*.4)
        return a.finish(.69,.1)
    else:
        # Resurrection and a discovery cadence.
        for j,f in enumerate((196,294,392,494) if i==188 else (147,220,294,370)):
            s(.128*j,f,.36,.47,.046,pan=.19*(-1)**j)
            a.ring(.128*j,f*2,.21,.17)
        a.air(0,776,.67,.4)
    return a.finish(.81,.23)


if __name__=="__main__":
    print("Render the complete bank with python Tools/Soundtrack.py")
