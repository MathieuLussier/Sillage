"""Original Sillage score. Python 3, NumPy. Render 32 kHz stereo signed PCM, seamless loop points."""
from pathlib import Path
import numpy as np
from numpy import pi,sin,exp,cos
out=Path(__file__).resolve().parents[1]/'Content'/'Score'
out.mkdir(parents=True,exist_ok=True)
rng=np.random.default_rng(7721)
sr=32000
beat=.5
def render(name,a,level=.65):
    b=a.copy()
    b-=b.mean(axis=0)
    b=np.tanh(b*1.18/(max(.001,abs(b).max())))*level
    (b*32767).astype('<i2').tofile(out/(name+'.pcm'))
    print(name,len(b),round(float(np.sqrt((b*b).mean())),3))
def buf(length):
    global song
    song=np.zeros((round(sr*length),2))
def add(start,src,gain,pan=.5):
    v=src[:,None]*np.sqrt([1-pan,pan])*gain
    pos=round(start*sr)%len(song)
    n=min(len(song)-pos,len(src))
    song[pos:pos+n]+=v[:n]
    if n<len(src):song[:len(src)-n]+=v[n:]
def ticks(d):return np.arange(round(sr*d))/sr
def noise(t,wide=1):
    v=rng.normal(0,1,len(t))
    if wide>1:v=np.convolve(v,np.hanning(wide),mode='same')/wide**.5
    return v
def note(b,m,d,g,instr='harp',pan=.5):
    t=ticks(d)
    f=440*2**((m-69)/12)
    w=t*2*pi*f
    if instr=='harp':
        v=(sin(w+.83*sin(2*w)*exp(-12*t))+.29*sin(2.002*w)+.14*sin(3.01*w)+.13*sin(4.934*w)*exp(-7*t))*exp(-4*t/d)
    if instr=='bell':
        v=(sin(w)+.44*sin(2.005*w)*exp(-5*t)+.28*sin(3.993*w)*exp(-4*t)+.22*sin(5.26*w)*exp(-6*t))*exp(-3*t/d)
    if instr=='reed':
        k=w+.096*sin(32*t)-2*exp(-17*t)
        v=(sin(k)+.17*sin(2*k)+.038*noise(t,9))*np.sin(pi*t/d)**.65
    if instr=='bow':
        v=(sin(w-.15*sin(13*t))+sin(w*1.003)+.32*sin(2*w)+.11*sin(3*w))*.5*np.sin(pi*t/d)**.7
    if instr=='low':
        v=np.tanh(1.4*sin(w+.45*exp(-8*t)*sin(2*w))+.4*sin(w*2)+.19*sin(w*3))*exp(-1.8*t/d)
    v*=np.minimum(t*380,1)*np.minimum((d-t)*36,1)
    add(b*beat,v,g,pan)
def drum(b,kind,g):
    t=ticks(.62)
    if kind==0: v=sin(2*pi*(53*t-3.3*exp(-30*t)))*exp(-10*t)+.28*noise(t,6)*exp(-150*t)
    if kind==1: v=sin(2*pi*(183*t-.48*exp(-45*t)))*exp(-25*t)+.62*noise(t,3)*exp(-15*t)
    if kind==2: v=(noise(t)-noise(t,9))*.5*exp(-60*t)
    if kind==3: v=sin(2*pi*(81*t-1.3*exp(-25*t)))*exp(-9*t)+.36*noise(t,12)*exp(-22*t)
    add(b*beat,v*(1-exp(-900*t)),g,rng.uniform(.37,.63))
def echo():
    orig=song.copy()
    for d,g in [(.011,.08),(.037,.10),(.12,.11),(.375,.22),(.75,.11),(1.125,.06)]:
        song[:]+=np.roll(orig[:,::-1],round(d*sr),axis=0)*g
chords=[(38,57,60,64,65),(34,53,57,60,62),(41,53,57,60,67),(36,55,60,62,64),
        (38,53,57,62,64),(31,53,58,62,65),(34,53,57,60,62),(33,52,57,62,64)]
melody=[(69,72,74,76),(77,76,74,69),(72,69,67,65),(67,69,72,76),
        (74,81,77,76),(74,72,70,65),(69,65,62,60),(64,67,69,72)]
for mood in range(4):
    buf(64)
    for bar in range(32):
        i=bar%8
        root,*chord=chords[i]
        b=bar*4
        for j,n in enumerate(chord):
            note(b-.28+j*.12,n-12 if j<2 else n,3.15,.128 if mood!=3 else .17,'bow',.16+j*.21)
        for j,n in enumerate([0,1,2,3,2,1,3,2]):
            if (mood and (j%3 or i%2)) or (not mood and j%3==0):
                note(b+j*.5,chord[n]+12*(bar%16>=8),1.54,.22 if j%2==0 else .13,'harp',.22+.46*(j%3==1))
        if bar%8 in (0,1,2,4,5,7):
            mel=melody[i]
            for j,off in enumerate([.01,1.5,2,3.5]):
                if (bar%4==1 and j==3) or (bar%16>8 and j==1):continue
                note(b+off,mel[j]+(12 if bar>=24 and j%2==0 else 0),[1.1,.5,.9,.55][j],
                    .21 if mood else .26,'bell' if (bar//8)%2 else 'harp',.67)
        if bar%8 in (1,3,4,6) and mood<3:
            note(b,melody[i][0]-12,1.6,.22,'reed',.38)
            note(b+2.8,melody[i][2]-12,.86,.18,'reed',.45)
        note(b,root,1.97,.39,'low',.5)
        if mood:
            for j in ([0,2.5] if mood==1 else [0,1.5,2,3.5]):
                drum(b+j,0,.69)
                note(b+j,root+(12 if j>2 else 0),.42,.39,'low')
            for j in range(8):
                if j%2 or mood>1: drum(b+j*.5,2,rng.uniform(.064,.141))
            for j in [1,3]:drum(b+j,1,.32 if mood>1 else .2)
            if bar%4==3:
                for j in [3,3.25,3.5,3.75]:drum(b+j,3,.46)
        if mood>=2:
            for j in range(16):
                n=(j//4+2*(j%2))%4
                if (j+bar)%3: note(b+j*.25,chord[n]+(0 if mood==2 else -12),.21,.16,'low',.32 if j%2 else .71)
        if mood==3:
            for j in [0,.75,1.75,2,3,3.75]:
                drum(b+j,3,.52)
                note(b+j,root+12,.33,.29,'bow')
            note(b,root+19,1.97,.27,'bow')
    echo()
    render('m'+str(mood),song,.77)
buf(16)
t=ticks(16)
for c in range(2):
    v=noise(t,215)*.43+noise(t,40)*.12
    song[:,c]=v*(.43+.2*sin(2*pi*t/4)+.2*cos(2*pi*(t+c)/8))*np.sin(pi*t/16)**.29
render('wind',song,.31)
# Fire impact kill critical hurt dash cut spark heal level major alarm storm secret chain pulse focus accept deny death
for idx,(dur,f0,f1,breath) in enumerate([
    (.13,1260,380,.13),(.12,440,88,.49),(.36,187,44,.59),(.32,1360,366,.35),
    (.41,168,48,.44),(.39,167,890,.88),(.68,1240,152,.61),(.22,1397,784,.22),
    (.62,392,784,.06),(.96,587,880,.05),(1.64,98,24,.45),(.48,240,277,.06),
    (1.1,146,391,.35),(1.35,1175,880,.06),(.18,1301,80,.81),(.47,488,126,.31),
    (.084,742,881,.06),(.23,659,988,.05),(.21,216,193,.11),(2,330,82,.04)]):
    buf(dur)
    t=ticks(dur); u=t/dur
    ph=2*pi*(f1*t+(f0-f1)*dur*.2*(1-exp(-5*u)))
    tone=sin(ph+(.7 if idx in (2,4,10,14) else .1)*sin(2*ph))+.13*sin(1.5*ph)
    v=(tone*(1-breath)+noise(t,5 if idx in (1,3,6,14) else 29)*breath)*exp(-5*u)
    if idx==5:v=(tone*.17+noise(t,18)*.86)*np.sin(pi*u)**1.7
    if idx==6:v+=.54*sin(ph*.22)*exp(-6*u)
    if idx in (8,9,13,17,19):
        v*=.18
        for j,n in enumerate(([69,65,62,57] if idx==19 else [74,81,86,89])):
            note(j*dur*.27,n-12 if idx==19 else n,dur*(1-j*.136),.87,'bell',.29+j*.12)
    if idx==11:v+=.3*sin(2*pi*330*t)*exp(-7*t)
    add(0,v*np.minimum(1,t*810)*np.minimum(1,(dur-t)*95),1)
    render('s'+str(idx),song,.81)
