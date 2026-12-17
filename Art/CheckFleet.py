"""Contrôle d'intégrité des personnages avant cuisson. Python standard."""
from math import isfinite,hypot
from pathlib import Path

def check(path):
    expected={f'{part}{i}' for part in ('body','left','right','sword','guard') for i in range(9)}
    expected.update(f'foe{i}' for i in range(25))
    stats={}
    name=None
    with path.open(encoding='ascii') as src:
        for idx,line in enumerate(src,1):
            if line.startswith('mesh '):
                name=line[5:].strip()
                assert name in expected and name not in stats,(idx,name)
                stats[name]=[0,0,10,0]
                continue
            values=line.split()
            assert len(values)==13 and name,(idx,name)
            coords=list(map(float,values[:9]))
            assert all(isfinite(v) for v in coords),(idx,name)
            assert all(0<=int(v)<=255 for v in values[9:12]),(idx,name)
            assert 0<=int(values[12])<=4,(idx,name)
            x,y,z,q,r,s,k,l,m=coords
            a,b,c=q-x,r-y,s-z
            d,e,f=k-x,l-y,m-z
            assert hypot(b*f-c*e,c*d-a*f,a*e-b*d)>1e-10,(idx,name)
            n,rad,lo,hi=stats[name]
            stats[name]=[n+1,max(rad,hypot(x,y),hypot(q,r),hypot(k,l)),min(lo,z,s,m),max(hi,z,s,m)]
    assert stats.keys()==expected,expected ^ stats.keys()
    for name,(n,rad,lo,hi) in stats.items():
        if name.startswith('foe'):
            assert abs(rad-1)<.000002 and lo==0 and .75<hi<4,name
            assert 0<n<=(1500 if int(name[3:])<15 else 5000),name
        else:
            assert 0<n<=2500 and rad<2 and lo>=0 and hi<2.6,(name,rad,lo,hi)
            if name.startswith(('left','right')): assert lo==0,name
        print(f'{name:10} {n:5} tri  r={rad:5.2f}  z=[{lo:6.3f},{hi:5.3f}]')
    print(f'OK  {len(stats)} meshes / {sum(m[0] for m in stats.values())} triangles')
if __name__=='__main__':
    check(Path(__file__).with_name('Fleet.txt'))
