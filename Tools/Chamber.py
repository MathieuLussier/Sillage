"""Offline instrument palette. VSCO 2 Community Edition by Versilian Studios, CC0.
The source checkout stays local. No sampler or Python runtime ships with the game.
"""
import math
import subprocess
from functools import lru_cache
from pathlib import Path
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
LIB=ROOT/"Local/A11/VSCO"
SCORE=ROOT/"Content/Score"
RATE=32000
REV='440300901dfe'
PALETTE={
    'cello':('Strings/Cello Section/susvib/susvib_{}_v1_1','C1 G1 D2 F2 A2 C3 E3 G3'),
    'bow':('Strings/Cello Section/spic/spic_{}_v2_RR1','E1 G1 D2 A2 E3'),
    'harp':('Strings/Harp/KSHarp_{}_mf','A2 C3 E3 G3 B3 D4 F4 A4 C5'),
    'strings':('Strings/Violin Section/susVib/VlnEns_susVib_{}_v1','G2 B2 D3 A3 C4 E4 G4 B4'),
    'horn':('Brass/F Horn/sus/MOHorn_sus_{}_v2_1','G1 D2 F2 A2 C3'),
    'pipe':('Woodwinds/Flute/susvib/LDFlute_susvib_{}_v1_1','C3 E3 A3 C4 E4 A4 C5'),
    'reed':('Woodwinds/Oboe/Sus/Oboe_Sus_{}_v1_Main','D3 F3 D4 F4'),
}
HITS=dict(bass='BDrumNewhit_v5_rr1_Sum',soft='BDrumNewhit_v2_rr2_Sum',cym='cymbal-crash1_mp_rr1',
          gong='gongHit_p',scrape='gongscrape_pp',anvil='Anvil_Hit1_v1_Sum',bar='BrakeDrum1_Hammer_v2_Sum',
          bell='TB_hit_C4_v4_rr1',chimes='BellTree_Stroke1_v1_Sum',clave='Claves1_Hit_v2_rr1_Sum',
          skin='Conga-HitN_v3_rr1_Sum',log='LogDrumLo_MedM_v2_rr1_Sum',tamb='Tamb1-Shake_v1_rr1_Sum',
          silver='Triangle3-Hit_v1_rr1_Sum')

def clips():
    return [pat.format(k)+'.wav' for pat,notes in PALETTE.values() for k in notes.split()]+[
        'Percussion/'+stem+'.wav' for stem in HITS.values()]

def fetch():
    if not LIB.exists():
        LIB.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(['git','clone','--no-checkout','--filter=blob:none',
            'https://github.com/sgossner/VSCO-2-CE.git',str(LIB)],check=True)
    tree=subprocess.check_output(['git','ls-tree','-r','--name-only',REV],cwd=LIB,text=True).splitlines()
    missing=set(clips())-set(tree)
    if missing:
        raise ValueError(missing)
    from urllib.request import urlopen
    from urllib.parse import quote
    from concurrent.futures import ThreadPoolExecutor
    from hashlib import sha1
    head=subprocess.check_output(['git','rev-parse',REV],cwd=LIB,text=True).strip()
    hashes={z.split('\t')[1]:z.split()[2] for z in subprocess.check_output(
        ['git','ls-tree','-r',REV],cwd=LIB,text=True).splitlines()}
    def download(path):
        dst=LIB/path
        for attempt in range(3):
            try:
                if dst.exists():
                    data=dst.read_bytes()
                else:
                    with urlopen('https://raw.githubusercontent.com/sgossner/VSCO-2-CE/'+head+'/'+quote(path),timeout=30) as stream:
                        data=stream.read()
                if sha1(f'blob {len(data)}\0'.encode()+data).hexdigest()!=hashes[path]:raise ValueError(path)
                if not dst.exists():
                    dst.parent.mkdir(parents=True,exist_ok=True)
                    dst.write_bytes(data)
                return
            except OSError:
                if attempt==2: raise
    with ThreadPoolExecutor(max_workers=4) as pool:
        list(pool.map(download,clips()))



def key(note):
    return 24+int(note[-1])*12+'C D EF G A B'.index(note[0])

@lru_cache(None)
def instrument(path):
    raw=subprocess.check_output(['ffmpeg','-nostdin','-v','error','-i',str(LIB/path),
        '-ar',str(RATE),'-ac','1','-f','f32le','pipe:1'])
    x=np.frombuffer(raw,dtype='<f4').astype(np.float64)
    x-=x.mean()
    crest=max(np.abs(x))
    start=np.argmax(abs(x)>crest*.042)
    x=x[max(0,start-208):]
    return x/crest

@lru_cache(224)
def voice(name,pitch):
    if name in HITS:
        return instrument('Percussion/'+HITS[name]+'.wav'),pitch
    pattern,notes=PALETTE[name]
    # The harp uses scientific pitch notation, the sections label middle C as C3.
    shift=12 if name=='harp' else 0
    root=min(notes.split(),key=lambda k:abs(pitch-key(k)+shift))
    return instrument(pattern.format(root)+'.wav'),pitch-key(root)+shift


def fade(x,seconds,enter):
    n=min(len(x),round(seconds*RATE))
    if n:
        if enter:x[:n]*=np.linspace(0,1,n)**1.2
        else:x[-n:]*=np.linspace(1,0,n)**1.2


class Stage:
    def __init__(self,seconds,seed,loop=False):
        self.rng=np.random.default_rng(seed)
        self.loop=loop
        self.mix=np.zeros((int(round(seconds*RATE)),2))

    def place(self,x,at,amp,pan):
        i=round(RATE*at)
        n=len(self.mix)
        if self.loop:
            i%=n
        elif i<0:
            x=x[-i:]
            i=0
        if i>=n:return
        lim=min(n-i,len(x))
        where=self.mix[i:i+lim]
        for side in (0,1):
            sign=side*2-1
            scale=amp*math.sqrt(max(0,1+sign*pan))
            where[:,side]+=x[:lim]*scale
            if self.loop and lim<len(x):
                wrap=min(n,len(x)-lim)
                self.mix[:wrap,side]+=x[lim:lim+wrap]*scale

    def play(self,name,pitch,at,seconds,amp,pan=0):
        src,offset=voice(name,pitch)
        ratio=2**((offset+self.rng.uniform(-.044,.044))/12)
        length=min(round(RATE*seconds),int((len(src)-1)/ratio))
        t=np.arange(length)*ratio
        i=t.astype(np.int32)
        x=src[i]+(src[i+1]-src[i])*(t-i)
        sustained=name in ('strings','cello','horn','pipe','reed')
        fade(x,min(.071,seconds*.14) if sustained else .0008,True)
        fade(x,min(.34 if sustained else .21,seconds*.34),False)
        self.place(x,at,amp*self.rng.uniform(.928,1.056),pan)

    def noise(self,at,dur,freq,width,amp,pan=0,attack=.14,decay=.63):
        n=int(dur*RATE)
        k=1<<(n-1).bit_length()
        f=np.fft.rfftfreq(k,1/RATE)
        a=np.fft.rfft(self.rng.standard_normal(k))
        a*=np.exp(-.5*((f-freq)/width)**2)*np.minimum(f/65,1)**2
        v=np.fft.irfft(a,k)[:n]
        v*=.255/max(v.std(),1e-8)
        fade(v,dur*attack,True)
        fade(v,dur*decay,False)
        self.place(v,at,amp,pan)

    def room(self,depth):
        # Independent sparse reflections and a diffuse, dark tail.
        n=len(self.mix)
        length=round(RATE*min(n/RATE*.80,.82+depth*.94))
        size=1<<(n+length-2).bit_length()
        dry=self.mix.mean(axis=1)
        spec=np.fft.rfft(dry,size)
        for side in range(2):
            impulse=self.rng.normal(size=length)
            impulse=np.convolve(impulse,np.hanning(15),'same')
            impulse*=np.exp(-np.arange(length)*6/length)
            impulse[:750]=0
            impulse*=depth/np.linalg.norm(impulse)
            for j,delay in enumerate([.026,.057,.094,.142]):
                impulse[int((delay+.009*side)*RATE)]+=depth*(.48-.076*j)
            wet=np.fft.irfft(spec*np.fft.rfft(impulse,size),size)
            self.mix[:,side]+=wet[:n]
            if self.loop:self.mix[:length,side]+=wet[n:n+length]

    def save(self,name,peak=.72,rms=.145,depth=.22):
        if depth:self.room(depth)
        m=self.mix
        m-=m.mean(axis=0)
        if not self.loop:
            for channel in m.T:
                fade(channel,.001,True)
                fade(channel,.056,False)
        else:
            # A short bridge at the seam keeps stereo tails continuous.
            n=min(96,len(m)//4)
            m[-n:]+=(m[0]-m[-1])*np.linspace(0,1,n)[:,None]**2
        m*=min(1.6/max(abs(m.min()),m.max(),1e-8),rms/peak/max(1e-8,np.sqrt((m*m).mean())))
        raw=(np.tanh(m)*peak*32767).astype('<i2')
        raw.tofile(SCORE/(name+'.pcm'))
        return raw


def degree(i):
    return 38+12*(i//7)+(0,2,3,5,7,8,10)[i%7]


# Individual contours and harmonic colours, all rooted in the same modal family.
# The melody leaves space for the response on the fourth and eighth bars.
SONGS=[
    (86,6,'pipe',    (0,3,5,6,0,2,3,4), (7,9,11,12,11,8),0),
    (112,4,'horn',   (0,5,3,6,2,5,4,0), (4,7,8,9,7,6),1),
    (103,3,'reed',   (0,2,6,3,0,5,4,4), (9,8,11,9,7,4),1),
    (124,4,'strings',(0,0,5,4,6,3,2,0), (7,4,9,8,6,4),2),
    (136,4,'horn',   (0,4,5,4,0,6,3,4), (4,5,4,3,2,1),3),
    (96,3,'pipe',    (2,6,0,3,5,2,6,2), (9,11,14,13,11,9),0),
    (78,4,'reed',    (3,0,5,2,3,6,4,0), (4,8,7,9,4,3),0),
    (75,3,'cello',   (0,5,0,4,3,0,6,4), (2,1,0,4,3,-1),1),
    (128,4,'strings',(5,3,0,6,5,2,3,4), (7,11,9,8,7,6),2),
    (74,4,'pipe',    (0,5,3,6,0,3,4,0), (4,7,8,11,9,7),0),
    (94,4,'reed',    (0,3,2,6,5,3,4,0), (7,4,7,8,9,11),1),
    (116,4,'strings',(0,6,5,3,4,5,4,0), (7,6,7,9,8,6),2),
    (136,4,'horn',   (0,5,0,6,3,5,4,0), (4,7,6,5,4,2),3),
    (136,4,'horn',   (0,1,5,4,0,5,6,4), (7,5,4,1,0,4),4),
]


def song(site):
    bpm,meter,lead,roots,cell,force=SONGS[site]
    beats=60/bpm
    bars=24 if site<9 else 16
    main=Stage(bars*meter*beats,827+site,True)
    live=Stage(8*meter*beats,737+site,True)
    for bar in range(bars):
        phrase=bar//8
        start=bar*beats*meter
        base=roots[bar%8]
        root=base-7 if base>4 else base
        length=beats*meter
        play=main.play
        play('cello',degree(root),start-.042,length+.38,.44,-.17)
        if bar%8!=7:
            play('strings',degree(root+9),start+.09,length+.35,.265,.42)
            play('strings',degree(root+11),start+.035,length+.46,.21,-.52)
        if phrase!=1 or force<2:
            for j in range(meter*2):
                offset=(0,4,7,9,11,7,4,9,7,11,9,4)[j]
                if bar%4==3 and j>=meter:continue
                if (site in (4,7,12,13) or bar%3==2) and j%2:continue
                play('harp',degree(root+offset+7*(site in (0,5,6,9) and j%2)),
                     start+j*beats*.5+main.rng.uniform(-.014,.014),1.65,.69 if not j else .41,-.47+.09*j)
        if bar%4!=3:
            anchor=(bar%4)*2
            line=lead if phrase!=1 else ('strings' if lead!='strings' else 'reed')
            # Call, pause, reply. The final statement changes register.
            for j in range(2 if bar%4!=1 else 3):
                where=(0,meter*.5,meter-.75)[j]
                degree_id=cell[(anchor+j+phrase*2)%6]
                pitch=degree(degree_id)
                if line=='pipe' and pitch<62:pitch+=12
                if line=='horn' and pitch>60:pitch-=12
                if phrase==2 and line=='strings':pitch+=12
                sustain=(.54*meter if j==0 else .285*meter if bar%4==1 else .47*meter)
                play(line,pitch,start+beats*where-.044,sustain*beats+.155,.67 if line!='reed' else .48,.14)
        elif phrase!=1:
            for j in range(3):
                play('harp',degree(root+7+(4,2,0)[j]),start+beats*j*.5,1.93,.49,.21)
        if force:
            play('soft',-2,start,1.36,.29+force*.07)
        if force>=2 or phrase==1:
            for j in range(meter):
                play('bow',degree(root+(0,4,7,4,2,0)[j]),start+beats*j,.45,.49,-.16)
            if bar%4==3:play('cym',-4,start+length-beats,2.5,.21)
        if force>=3:
            for j in (1.5,2,3.5):
                play('bass' if j==2 else 'skin',-4,start+j*beats,1,.5)
            if force==4:
                play('gong',-6,start,2.8,.43)
                play('horn',degree(root+4),start,length-.16,.48,.35)
        if bar>=8:continue
        # Eight-bar performance layer always follows the exact score cursor.
        for j in range(meter*2):
            if j in (0,3,4,meter*2-1):
                live.play('bass' if j%2==0 else 'skin',-3,start+beats*j/2,.88,.89 if not j else .58)
            if j%2 or bar%2:
                live.play('bow',degree(root+(0,4,7,4)[j%4]),start+beats*.5*j,.36,.53,-.25+.22*(j%3))
            if j%2 and bar%4!=3:live.play('tamb',-5,start+beats*.5*j,.23,.27,.28)
        if bar%4==3:live.play('cym',-2,start+length-beats*.5,2.15,.29,-.3)
    name='act'+str(site) if site<9 else 'm'+str(site-9) if site<13 else 's184'
    main.save(name,.69,.15 if site!=13 else .166,.31)
    if site<9:live.save('surge'+str(site),.63,.128,.155)
    print('Composed',name,flush=True)
