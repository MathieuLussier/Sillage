"""Offline geometry of the published data, completely independent of Flight.cpp.
A constructive escape at 5.6 m/s must exist after 220 ms of inaction. Does not
claim that a player can read the sign or that any live encounter is won.
"""
import math,sys,re,hashlib
from dataclasses import dataclass
from pathlib import Path
from collections import Counter
import numpy as np
BASE=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
@dataclass(frozen=True)
class Shape:
    x: float
    y: float
    u: float
    v: float
    radius: float
    seconds: float
    at: int
    form: str

    def when(self):
        return .75 if self.form == 'Drain' else self.seconds

    def width(self):
        return self.radius if self.form == 'Drain' else self.radius + .24


@dataclass(frozen=True)
class Pattern:
    name: str
    group: str
    id: int
    beat: int
    recovery: float
    strikes: tuple


def read_score(text):
    # The source review has the numeric table only. Check the actual wire
    # values instead of replaying the studio generator in the geometry test.
    shapes = []
    data = []
    raw, rest = text.split('constexpr ChapterPart ChapterParts[]={\n')
    values, table = rest.split('};\nconstexpr ChapterSequence ChapterScore[]={\n')
    parts, suffix = table.split('};\nstatic_assert')
    number = r'(-?\d+\.\d*)f'
    rule = re.compile(r'    \{\{' + number + ',' + number + r'\},\{' + number + ',' +
                      number + r'\},' + number + ',' + number + r',([0-4]),(Mine|Blast|Drain|Beam)\},')
    for line in values.splitlines():
        found = rule.fullmatch(line)
        assert found, 'invalid geometry record'
        fields = found.groups()
        item = Shape(*map(float, fields[:6]), int(fields[6]), fields[7])
        assert .75 <= item.seconds <= 5 and item.radius > 0
        shapes.append(item)
    token = re.compile(r'    \{(\d+),(\d+),' + number + r'\}, // ([BCMDE])(\d\d)-(\d\d)')
    consumed = 0
    for line in parts.splitlines():
        found = token.fullmatch(line)
        assert found, 'invalid sequence record'
        first, count, wait, kind, owner, beat = found.groups()
        assert int(first) == consumed and 1 <= int(count) <= 12
        consumed += int(count)
        group = tuple(shapes[int(first):consumed])
        assert len(group) == int(count) and sum(4 if s.at == 3 else 1 for s in group) <= 15
        data.append(Pattern(kind + owner + '-' + beat, kind, int(owner)-1, int(beat), float(wait), group))
    assert consumed == len(shapes) == 701
    index = {(s.group, s.id, s.beat) for s in data}
    assert index == {(g, i, n) for g, total in zip('BCMDE', (10, 2, 4, 1, 1))
                     for i in range(int(g == 'B'), 12) for n in range(total)}
    return data
ANGLES=np.arange(72)*math.pi/36
# Stop at a chosen distance, rather than crossing another front after escaping.
RAYS=np.tile(np.stack([np.cos(ANGLES),np.sin(ANGLES)],axis=1),(6,1))
STOPS=np.repeat([.0,1.8,3.45,4.85,6.4,8.1],len(ANGLES))
def walk(t):
    return RAYS*np.minimum(STOPS[:,None],max(0,t-.22)*5.6)
def distance(p,a,b):
    d=b-a
    if np.dot(d,d)>.00001:
        k=np.clip((p-a)@d/np.dot(d,d),0,1)
        return np.linalg.norm(p-a-d*k[:,None],axis=1)
    return np.linalg.norm(p-a,axis=1)
def hit(shapes,caster,people):
    selected=[]
    for p in people:
        if all(np.dot(p-x,p-x)>=4.8*4.8 for x in selected):selected.append(p)
    for s in shapes:
        for o in ([people[0]],[caster],[np.zeros(2)],selected,[(people[0]+caster)*.5])[s.at]:
            a=o+[s.x,s.y]
            b=o+[s.u,s.v] if s.form=='Beam' else a
            t=math.ceil(60*s.when()-1.e-6)
            # Include one simulation step on both sides of the contact, as
            # well as every active frame for a sustained ground effect.
            window=(max(t-1,0),math.ceil(60*s.seconds)+1)
            yield (a,b,s.width(),window)
def lines(data, text):
    # The original comparison remains mandatory in the private studio.
    workshop = BASE/'Art/Phase6/Atelier'
    if (workshop/'Portee.py').is_file():
        sys.path.insert(0,str(workshop))
        from Portee import header
        assert text == header()
    offsets=re.findall(r'\{(\d+),(\d+),[.\df]+\}, // ([BCMDE]\d\d-\d\d)',text)
    assert len(offsets)==len(data)==206
    start=0;digest=set()
    for (first,n,label),s in zip(offsets,data):
        assert int(first)==start and int(n)==len(s.strikes) and s.name==label
        start+=int(n)
        assert max(h.seconds for h in s.strikes)<s.recovery and all(h.radius>=.38 for h in s.strikes)
        if s.group=='B' and s.beat in (3,7):assert s.recovery-max(h.seconds for h in s.strikes)>=1.31
        for h in s.strikes:
            a=np.array([h.x,h.y]);b=np.array([h.u,h.v]) if h.form=='Beam' else a
            d=b-a
            if np.linalg.norm(d)<.001:
                assert h.form!='Beam';u=np.array([1,0])
            else:u=np.array([-d[1],d[0]])/np.linalg.norm(d)
            probes=(a+b)*.5+u*(h.width()+np.array([[-.001],[0],[.001]]))
            assert np.max(abs(distance(probes,a,b)-h.width()-np.array([-.001,0,.001])))<1.e-8
        digest.add(s.name)
    assert start==701 and len(digest)==len(data)
    for i in range(1,12):
        phases=[[s for s in data if s.id==i and s.group=='B' and phase*4<=s.beat<phase*4+4] for phase in range(2)]
        assert all(a.strikes!=b.strikes for a,b in zip(*phases))
    print('SOURCE',hashlib.sha256(text.encode()).hexdigest(),len(data),'programs',start,'shapes',start*3,'metric probes',flush=True)
def examine():
    text = (BASE/'Source/Sillage/ChapterScore.inl').read_text('utf8')
    data = read_score(text)
    lines(data, text)
    traces=Counter();fails=[];different=0
    for seq in data:
        worst=100.
        for d in (4.8,8.6,12.2):
            caster=np.array([-d*.63,0.])
            for players in (1,4):
                for together in range(2 if players==4 else 1):
                    people=np.array([[.37*d,0],[1.9,5.31],[1.9,-5.31],[-3.2,-4.81]])[:players]
                    if together:people=people[:1]+np.array([[0,0],[0,1.4],[0,-1.4],[1.43,0]])
                    threats=list(hit(seq.strikes,caster,people))
                    for actor,p in enumerate(people):
                        # All paths end before the edge of a representative
                        # room. Pillars, boss body and live allied effects
                        # are tested separately in the actual game.
                        available=np.linalg.norm(p+RAYS*STOPS[:,None],axis=1)<(16.5 if seq.group=='B' else 9.75)
                        gap=np.full(len(STOPS),50.)
                        for a,b,r,(lo,hi) in threats:
                            for tick in range(lo,hi+1):
                                gap=np.minimum(gap,distance(p+walk(tick/60),a,b)-r)
                        clearance=float(np.max(np.where(available,gap,-100.)))
                        worst=min(worst,clearance)
                        if clearance<.15:fails.append((seq.name,d,players,together,actor,round(clearance,3)))
                        if gap[0]<0:different+=1
                        traces[seq.group]+=1
        print('TEST',seq.name,'minimum=%.3f'%worst,flush=True)
    for case in fails:print('NO EXIT',*case)
    print('sequences',len(data),'starts',sum(traces.values()),'requiring movement',different,'failed',len(fails))
    if fails:raise SystemExit(1)
if __name__=='__main__':examine()
