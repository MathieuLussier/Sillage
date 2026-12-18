"""Original animal calls, alert motifs, weather beds and percussion for Act I.
32 kHz interleaved little-endian stereo. IDs 53..81 follow FOrchestre::Init.
"""
from pathlib import Path
import numpy as np

folder=Path(__file__).resolve().parents[1]/'Content'/'Score'
folder.mkdir(exist_ok=True,parents=True)
rate=32000
rng=np.random.default_rng(20904)
tau=2*np.pi

def canvas(seconds):
    global mix
    mix=np.zeros((int(seconds*rate),2))
def place(at,signal,level=1,pan=0):
    start=int(at*rate)%len(mix)
    y=signal[:,None]*np.sqrt([1.-pan,1.+pan])*level
    n=min(len(y),len(mix)-start)
    mix[start:start+n]+=y[:n]
    if n<len(y):
        mix[:len(y)-n]+=y[n:]
def env(t,length,attack,decay):
    return np.minimum(t/attack,1)*np.minimum((length-t)/min(.085,length*.22),1)*np.exp(-decay*t/length)
def note(at,f,g,length,amp=1,grit=0,trill=0,pan=0,decay=3,attack=.01):
    t=np.arange(int(length*rate))/rate
    phase=tau*(f*t+(g-f)*t*t/(2*length))
    m=np.sin(phase+grit*np.sin(phase*1.98)+.08*np.sin(32*t))+.32*np.sin(phase*2.006)
    if trill:
        m*=.55+.45*np.cos(tau*trill*t)
    place(at,m*env(t,length,attack,decay),amp,pan)
def wash(at,length,lo,hi,amp=1,pan=0,attack=.014,decay=4,loop=False):
    n=int(length*rate)
    f=np.fft.rfftfreq(n,1/rate)
    z=np.fft.rfft(rng.normal(size=n))*np.clip((f-lo)/max(12,lo*.25),0,1)*np.exp(-((f/hi)**4))
    y=np.fft.irfft(z,n=n)
    y/=np.std(y)
    if not loop:y*=env(np.arange(n)/rate,length,attack,decay)
    place(at,y,amp,pan)
def bell(at,f,amp,span):
    for partial,ratio in enumerate((.5,1,1.19,1.51,2.04,2.74,4.18)):
        note(at,f*ratio,f*ratio*.998,span,amp/(1+partial*.42),decay=2.8+partial,attack=.006)
def drum(at,deep):
    note(at,75 if deep else 138,45 if deep else 69,.37,1,.1,attack=.002,decay=5)
    wash(at,.105,125,1350,.21,attack=.003)
def export(id,peak=.80):
    mix[:]-=np.mean(mix,axis=0)
    mix[:]*=peak*32000/np.max(np.abs(mix))
    assert np.isfinite(mix).all()
    mix.astype('<i2').tofile(folder/f's{id-5}.pcm')

# The wind-up and the release have different registers. The tails sit below
# level-up bells. No two consecutive attacks use a shared unpitched transient.
for k in range(8):
    canvas(1.18)
    if k==0:
        for a in (0,.115):
            wash(a,.075,1080,4900,.27,attack=.001)
            note(a,680,260,.095,.86,.55,attack=.001)
        note(.18,265,670,.66,.55,.6,28,decay=.8)
    if k==1:
        wash(0,.84,37,410,.44,attack=.15,decay=1.6)
        note(0,73,126,.78,1,1.4,21,decay=1,attack=.05)
        for i in range(5):note(.06+i*.077,220+i*33,690,.12,.28)
    if k==2:
        for a,p in ((278,-.4),(290,.4),(559,0)):
            note(0,a,a*1.63,.82,.5,.7,31,p,.95,.18)
    if k==3:
        for j in range(6):
            wash(.06*j,.14,68,180+j*130,.31,attack=.007)
        note(.23,105,52,.72,1,1.3,14)
        drum(.43,True)
    if k==4:
        for i,f in enumerate((293.66,349.23,440)):
            note(.17*i,f*.96,f,.71,.66,.26,6,.22*i-.21,1.52,.055)
    if k==5:
        for i,f in enumerate((720,425,930,570,640,354)):
            note(.064*i,f,f*.65,.118,.83,1.22,attack=.002)
            wash(.064*i,.088,680,3400,.19,attack=.002)
        note(.39,265,145,.62,.67,.72,23)
    if k==6:
        for a in (0,.215):
            note(a,172,79,.254,1,.92,33,attack=.018)
            note(a,515,223,.26,.29,.99,24)
    if k==7:
        wash(0,.81,180,880,.19,attack=.09,decay=1)
        note(0,115,260,.51,.97,1.3,37,attack=.087,decay=.71)
        note(.4,246,80,.61,.91,1.05,28)
    export(53+k)
    canvas(.78)
    root=(425,94,635,64,492,815,178,139)[k]
    note(0,root,root*.31,.45,.68,.55,k*3)
    for _ in range(4):
        at=rng.uniform(.023,.214)
        wash(at,.15,60+24*k,620+190*k,.18,pan=rng.uniform(-.28,.28))
    wash(.04,.63,50,370,.26)
    export(61+k,.60)

canvas(3.3)
for at,pan in ((0,-.2),(.12,.26),(.9,-.5),(1.3,.34)):
    wash(at,1.95,31,142,.42,pan,attack=.085)
wash(.05,.45,126,1700,.15)
export(69)
for id in range(70,75):
    canvas(1.94)
    if id==70:
        for a in (.04,.25,.52):note(a,277,197,.18,.65,.69,37)
    if id==71:
        for a in (.02,.41):
            note(a,691,410,.34,.49,1.15,33)
            wash(a,.34,1050,1870,.21)
    if id==72:
        for a,f in ((0,381),(.37,317),(.89,316)):
            note(a,f,f*.91,.42,1,.09,attack=.06)
    if id==73:
        wash(.1,1.28,93,402,.21,attack=.22)
        note(.04,142,216,.79,.31,1.3,24)
        note(.79,219,113,.49,.42,.84,31)
    if id==74:
        for i in range(9):
            f=rng.uniform(132,470)
            note(rng.uniform(0,1.56),f,f*2.44,.116,.5)
    export(id,.63)

canvas(3.5)
bell(.02,293.66,1,2.8)
bell(.52,220,.63,2.83)
export(75)
canvas(2.25)
wash(0,1.91,315,1260,.22,attack=.41)
for p in (-.51,.4):note(.15,349,392,1.68,.29,.12,4,p,1,.37)
export(76)
canvas(2.58)
for i,f in enumerate((293.66,440,587.33,698.46)):bell(.134*i,f,.52,1.75)
export(77)
canvas(1.34)
for i in range(2):note(.31*i,217-51*i,189-56*i,.81,.81,.4)
export(78)
canvas(8)
for pan in (-.78,.78):wash(0,8,560,5760,.12,pan,loop=True)
for _ in range(730):
    wash(rng.random()*8,.035,710,3970,.057,rng.uniform(-1,1),attack=.002)
export(79,.54)
canvas(9)
for _ in range(47):
    f=rng.uniform(2500,4180)
    note(rng.random()*9,f,f*.92,rng.uniform(.1,.52),.16,0,44,rng.uniform(-.8,.8),2,.038)
for pan in (-.62,.62):wash(0,9,235,1015,.03,pan,loop=True)
export(80,.52)
# Two bars at 120 bpm. The engine resamples at the tempo of the active theme.
canvas(4)
for beat in (0,1.5,2,3.5,4,5,5.5,6.5,7):
    drum(beat*.5,beat in (0,2,4,6.5))
export(81,.71)
# Footfall, emergence, sword, collapse, the host of the dead, impact, reward.
canvas(.23)
for at,f in ((0,750),(.023,1180),(.049,530)):
    note(at,f,f*.55,.081,.62,.24,decay=6,attack=.001)
wash(.004,.12,170,2300,.5,attack=.001,decay=7)
export(82,.65)
canvas(1.1)
wash(0,.93,80,850,.55,attack=.14)
for j in range(11):
    f=250+j*79
    note(.031*j,f,f*1.75,.27,.35,.38,pan=(-1)**j*.31,attack=.004)
note(.07,79,168,.91,.63,.02,7)
export(83)
canvas(.47)
wash(0,.14,550,3900,.38,attack=.023)
for f in (570,1260,1730,2550):note(.069,f,f*.94,.36,410/f,.16,attack=.001,decay=7)
note(.07,230,90,.16,.86,.15,attack=.002)
export(84,.73)
canvas(.81)
for j in range(14):
    f=rng.uniform(580,1950)
    note(.008*j+.0021*j*j,f,f*.33,.15,1-j/18,.26,pan=rng.uniform(-.37,.37),attack=.002)
wash(.12,.58,160,1080,.34)
export(85)
canvas(2.7)
for j,f in enumerate((73,110,146,155)):
    note(j*.088,f*.72,f,2.2,.97/j if j else 1,.08,6,(j-1.5)*.31,1.6,.13)
for j in range(25):
    f=rng.uniform(290,1340)
    note(.46+.055*j,f,f*.62,.32,.32,.27,pan=rng.uniform(-.56,.56),attack=.002)
drum(.38,True)
drum(1.24,True)
export(86,.87)
canvas(.66)
wash(0,.39,80,1500,.85,attack=.005,decay=6)
note(.006,280,47,.41,1,.32,attack=.003,decay=6)
note(.03,95,48,.57,.86,.15,attack=.002)
export(87)
canvas(.58)
for j,f in enumerate((1174.66,1760,2349.32)):
    note(.061*j,f*.96,f,.41,.52,.006,pan=(j-1)*.16,attack=.004,decay=6)
    note(.061*j,2.07*f,2.07*f,.16,.13,attack=.001)
export(88,.71)
print('Act I sound bank: 8 calls, 8 deaths, 10 field cues, 3 loop beds, 7 combat and reward cues')
