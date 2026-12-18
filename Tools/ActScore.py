"""Original score for the nine places in Act I. Python 3 + NumPy, stereo PCM 32 kHz."""
from pathlib import Path
import numpy as np

folder=Path(__file__).resolve().parents[1]/'Content'/'Score'
folder.mkdir(exist_ok=True,parents=True)
rate=32000
tau=np.pi*2
# D minor, modal variants. Each arrangement has its own meter, progression,
# lead, melodic cell, subdivision and percussion. Tails wrap on the loop.
places=[
    (86, 6,'flute', (0,3,6,0,5,3,4,0), (0,2,4,8,7,4),0),
    (112,4,'lute',  (0,5,3,6,0,2,3,4), (4,3,4,7,2,3,0,1),1),
    (103,3,'viol',  (0,2,5,3,6,3,4,4), (7,4,3,1,0,2),2),
    (124,4,'horn',  (0,0,6,5,3,5,4,0), (0,4,7,4,8,7,4,3),3),
    (136,4,'choir', (0,4,5,4,0,6,3,4), (7,6,4,7,3,2,1,4),4),
    (96, 3,'flute', (2,6,0,3,5,2,6,2), (2,4,7,8,9,7),0),
    (78, 4,'bell',  (3,0,5,2,3,6,4,0), (4,8,7,9,4,3,0,2),0),
    (75, 3,'choir', (0,5,0,4,3,0,6,4), (4,1,0,3,2,-1),1),
    (128,5,'viol',  (0,0,3,5,0,6,4,4), (0,2,3,4,7,6,4,2,3,1),3)
]
def scale(k):
    return 50+12*(k//7)+[0,2,3,5,7,8,10][k%7]
def place(pos,v,pan,gain):
    start=int(round(pos*rate))%len(mix)
    x=v[:,None]*np.sqrt([1-pan,pan])*gain
    n=min(len(v),len(mix)-start)
    mix[start:start+n]+=x[:n]
    if n<len(x):mix[:len(x)-n]+=x[n:]
def play(at,key,hold,voice,amp,pan=.5):
    t=np.arange(round(hold*rate))/rate
    f=440*2**((key-69)/12)
    w=t*tau*f
    if voice in ('lute','bell'):
        bright=voice=='bell'
        v=np.sin(w+.64*np.sin(2*w)*np.exp(-21*t))+.36*np.sin(w*2.003)+.22*np.sin((4.17 if bright else 3.005)*w)*np.exp(-3*t)
        env=np.exp(-(2.35 if bright else 4.1)*t/hold)
    elif voice=='drum':
        v=np.sin(tau*(f*t-1.7*np.exp(-52*t)))+.22*rng.normal(size=len(t))*np.exp(-64*t)
        env=np.exp(-9*t)
    else:
        attack={'horn':.068,'viol':.11,'choir':.23,'flute':.09}[voice]
        env=np.minimum(1,t/attack)*np.minimum(1,(hold-t)/(.14 if voice=='horn' else .32))
        vib=.12*np.sin(29*t+pan*5)*np.minimum(1,t*3)
        w=w+vib
        if voice=='horn':
            v=np.tanh(1.54*np.sin(w)+.61*np.sin(2*w)+.28*np.sin(3*w))+.18*np.sin(w*.998)
        elif voice=='viol':
            v=.5*(np.sin(w)+np.sin(w*1.003))+.32*np.sin(2*w)+.18*np.sin(w*3.002)+.08*np.sin(5*w)
        elif voice=='choir':
            v=sum(np.sin(w*a+np.sin(t*9+a)*.13) for a in [.995,1,1.006])/3+.25*np.sin(3*w)+.14*np.sin(4*w)
        else:v=np.sin(w)+.09*np.sin(2*w)+.09*np.sin(3*w)+.024*rng.normal(size=len(t))
    v*=env*np.minimum(1,t*245)*np.minimum(1,(hold-t)*52)
    place(at,v,pan,amp)
def save(name,level,loop=True):
    dry=mix.copy()
    for delay,g in [(.037,.15),(.117,.12),(.29,.18),(.438,.105),(.671,.074)]:
        n=round(rate*delay)
        mix[n:]+=dry[:-n,::-1]*g
        if loop:mix[:n]+=dry[-n:,::-1]*g
    mix[:]-=mix.mean(0)
    signal=np.tanh(mix*level/max(.001,np.std(mix)))
    if not loop:signal*=np.minimum(1,np.linspace(0,18,len(signal)))[:,None]*np.minimum(1,np.linspace(12,0,len(signal)))[:,None]
    samples=np.rint(signal*30500).astype('<i2')
    samples.tofile(folder/(name+'.pcm'))
    print(name,round(len(samples)/rate,2),int(abs(samples).max()),round(float(np.std(samples)/32768),3))
for site,(tempo,meter,lead,bass,theme,pulse) in enumerate(places):
    rng=np.random.default_rng(5300+site)
    beat=60/tempo
    bars=16 if meter>=5 else 24
    mix=np.zeros((round(rate*beat*meter*bars),2))
    for bar in range(bars):
        b=bar*meter
        root=bass[bar%8]
        phrase=bar//8
        play(b*beat,scale(root)-12,meter*beat+.34,'viol' if pulse<3 else 'horn',.32)
        for j in (0,2,4):
            play((b+.07*j)*beat,scale(root+j),meter*beat+.49,'choir' if site in (4,6,7) else 'viol',.118,.2+.145*j)
        for j in range(meter*2):
            degree=[0,4,2,4,7,4,2,4][(j+phrase*2)%8]
            if (site!=7 or j%3==0) and (site!=4 or j%2==0):
                play((b+j*.5)*beat,scale(root+degree)+12*(site in (0,5,6)),1.18,'bell' if site in (6,7) else 'lute',.094 if j%2 else .169,.25+.43*(j%2))
        if pulse:
            for j in ([0] if pulse==1 else [0,1.5] if meter==3 else [0,1.5,2,3.5] if meter==4 else [0,1,3,4.5]):
                play((b+j)*beat,33 if j%1==0 else 43,.66,'drum',.45 if j==0 else .27)
            if pulse>2:
                for j in range(meter):
                    play((b+j)*beat,scale(root)-12,.47,'lute',.28)
                if bar%4==3:play((b+meter-.5)*beat,48,.44,'drum',.26)
        if bar%8!=7 or phrase==2:
            for j in range(0,len(theme),2):
                if (j==2 and bar%2) or (j==4 and phrase==0):continue
                idx=(j+bar%3+phrase)%len(theme)
                deg=theme[idx] if bar%4<2 else 7-theme[idx]
                start=(b+j*.5+(.5 if j==2 and meter>3 else 0))*beat
                play(start,scale(deg)+12*(site not in (3,7)),beat*(1.8 if j==0 and bar%2 else 1.03),lead,.205,.6)
        if bar%4==3:
            for j in (0,1,2):
                play((b+meter-1.5+j*.5)*beat,scale(root+[4,2,0][j])+12,.91,'bell' if not pulse else 'lute',.17,.36)
    save('act'+str(site),.144)
# A non-looping cadence with an answering horn and a final major third.
rng=np.random.default_rng(5353)
mix=np.zeros((rate*6,2))
for at,base,notes in [(0,38,(57,62)),(.53,34,(58,65)),(1.07,36,(60,67)),(1.61,33,(57,64)),(2.15,38,(57,62,66,69))]:
    final=at>2
    play(at,base,.9 if not final else 3.25,'horn',.39)
    play(at,34,.65,'drum',.56)
    for j,key in enumerate(notes):
        play(at+j*.033,key,.7 if not final else 3.36,'horn' if j==1 else 'choir',.35,.22+.17*j)
        play(at+j*.091,key+12,1.35 if not final else 2.89,'bell',.24,.75-.12*j)
save('laurel',.185,False)

# Beacon answered. A short rising fifth and an octave above, separate from level-up.
mix=np.zeros((rate*2,2))
for at,k in [(0,62),(.145,69),(.30,74)]:
    play(at,k,1.31,'bell',.46)
    play(at,k-12,.82,'horn',.27)
play(.30,38,1.5,'viol',.26)
save('s44',.19,False)
