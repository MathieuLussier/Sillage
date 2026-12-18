"""Original effects for the Amber Marches. Stereo, signed 16-bit LE, 32 kHz."""
from pathlib import Path
import numpy as np

out=Path(__file__).resolve().parents[1]/'Content/Score'
out.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(5079)
sr=32000
def noise(duration, width=1):
    sig=rng.standard_normal(duration)
    return sig if width==1 else np.convolve(sig,np.hanning(width),'same')/np.sqrt(width*.375)
def voice(length):
    global mix
    mix=np.zeros((round(length*sr),2))
def tone(start,duration,hz,end,decay,gain,pan=.5,grain=0,attack=.001):
    n=round(duration*sr)
    t=np.arange(n)/sr
    wave=noise(n,grain) if grain else np.sin(2*np.pi*t*(hz+.5*t*(end-hz)/duration))
    wave*=np.minimum(1,t/attack)*np.minimum(1,(duration-t)*68)*np.exp(-decay*t)
    p=round(start*sr)
    mix[p:p+n]+=gain*wave[:,None]*np.sqrt([1-pan,pan])
def write(i,level=.75):
    mix[:]-=mix.mean(axis=0)
    pcm=(np.tanh(1.6*mix/np.abs(mix).max())*(32767*level)).astype('<i2')
    pcm.tofile(out/f's{i-5}.pcm')
    print(i,len(pcm),round(float(np.sqrt(np.mean((pcm/32768.)**2))),4))

# Bone contact, then the quieter answer of the ribcage.
voice(.21)
for at,f,g in [(0,895,1),(.014,1850,.26),(.069,632,.57),(.094,1281,.19)]:
    tone(at,.11,f,f*.79,57,g)
    tone(at,.08,0,0,99,g*.55,grain=6)
write(35)
# Flecks of shale, compressed grass, echo between piers.
for i in (36,37,38):
    voice(.48)
    tone(0,.15,164,47,26,.69)
    tone(.005,.12,0,0,36,.55,grain=25 if i==37 else 9)
    for j in range(11):
        tone(rng.uniform(.016,.125),.051,0,0,61,.15,grain=9 if i==37 else 4)
    if i==37:tone(.012,.23,0,0,12,.22,grain=3,attack=.048)
    if i==38:
        for t,v in [(.059,.29),(.112,.22),(.182,.135)]:
            mix[round(t*sr):round(t*sr)+6400]+=mix[:6400,::-1].copy()*v
    write(i)
voice(2.25)
for pan,delay in [(.14,0),(.85,.35)]:
    tone(delay,1.67,0,0,2.4,.55,pan,95,.27)
    tone(delay,1.64,0,0,2.65,.23,pan,21,.37)
    for i in range(25):
        at=rng.uniform(.26,1.23)+delay
        f=rng.uniform(358,1540)
        tone(at,.147,f,f*1.53,39,rng.uniform(.018,.087),pan)
write(39)
voice(2.2)
for j in range(25):
    at=rng.uniform(.05,1.32)
    tone(at,.71,0,0,4.7,rng.uniform(.07,.25),at/1.5,rng.integers(4,32),.178)
write(40)
voice(1.23)
for j in (1,2,3):
    tone(.02,1.13,211*j,149*j,2,.44/j,.28,attack=.22)
    tone(.05,1.05,215*j,147*j,1.7,.32/j,.7,attack=.24)
write(41,.48)
voice(3.6)
for j,p in enumerate([.11,.82]):
    tone(.14*j,3.2,0,0,.91,.26,p,86,.67)
    tone(.22*j,3.14,367+j*9,258,.95,.12,p,attack=.84)
    tone(.38*j,2.6,721+j*4,847,1.05,.035,p,attack=.72)
write(42)
# Frost fracture with delayed falls and a short, filtered air tail.
voice(.84)
for j in range(7):
    at=rng.uniform(.001,.048)
    tone(at,.093,0,0,75,.63,grain=3)
    tone(at,.14,2490,733,55,.36)
for j in range(12):
    f=rng.uniform(1430,4620)
    at=.04+j*.031
    tone(at,.41,f,f*.994,12,.36*(1-at*2),rng.uniform(.1,.9))
tone(.003,.38,473,69,24,.7)
tone(.02,.62,0,0,5,.41,grain=12,attack=.041)
write(43)
voice(2.92)
for f,a in [(193,.6),(389,.82),(469,.21),(585,.42),(798,.23),(1141,.12)]:
    for p in [.22,.78]:tone(0,2.86,f+p*1.4,f,.82+f/900,a,p,attack=.004)
tone(0,.23,0,0,19,.59,grain=37)
write(44)
voice(.85)
tone(0,.77,192,56,3,.87,attack=.1)
tone(0,.7,384,177,3.8,.37,attack=.12)
tone(.016,.74,0,0,4.7,.54,grain=33,attack=.05)
write(45)
voice(.29)
tone(0,.23,118,44,21,.92)
tone(.008,.15,0,0,26,.4,grain=14)
tone(.019,.24,0,0,24,.4,grain=66)
write(46)
voice(.16)
tone(0,.155,0,0,9,.71,grain=29,attack=.062)
tone(.008,.14,406,85,12,.35,attack=.052)
write(47)
