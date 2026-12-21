"""Offline reader for the R3 animated mesh. No game process or player data."""
from pathlib import Path
import struct
import numpy as np

root = Path(__file__).resolve().parents[1]
folder = root/'Content/Motions'
names = 'idle walk run attack cast skill guard dodge hit death rise'.split()
with (folder/'hero7.pose').open('rb') as f:
    magic,bones,n,_,_ = struct.unpack('<4siiif',f.read(20))
    assert magic == b'SKA1' and n==len(names)
    f.seek(bones*76,1)
    clips = {}
    for _ in range(n):
        tag,length,seconds = struct.unpack('<24sif',f.read(32))
        clips[tag.rstrip(b'\0').decode()] = length
        f.seek(length*bones*40,1)
study=globals().get('referenceR3',False)
art=globals().get('stage')
path=root/'Local/ReaperPixel/Integration/R3.vr3' if study else (art or folder)/'hero7.vr3'
with path.open('rb') as f:
    magic,n,cloth,groups,faces,extra,*counts = struct.unpack('<4s5I11I',f.read(68))
    assert magic == b'VR03' and counts == [clips[k] for k in names]
    points = np.fromfile(f,[('xyz','<3f'),('rgb','3u1'),('fabric','u1'),('joint','u1')],n)
    tris = np.fromfile(f,'<i4',faces*3).reshape(-1,3)
    edges = np.fromfile(f,'<i4',extra*2).reshape(-1,2)
    data = np.fromfile(f,[('keys','<f4',(groups,8)),('cloth','<i2',(cloth,3))],sum(counts))
    assert len(data)==sum(counts) and not f.read(1)
assert tris.min()>=0 and tris.max()<n+extra
if extra:assert edges.min()>=0 and (edges.max(axis=1)<np.arange(n,n+extra)).all()
assert (points['joint'][:cloth]==255).all() and (points['joint'][cloth:]<groups).all()
assert np.isfinite(points['xyz']).all() and np.isfinite(data['keys']).all()
keys = data['keys']
assert np.allclose(np.linalg.norm(keys[:,:,3:7],axis=2),1,atol=.0001)
assert keys[:,:,7].min()>=0 and keys[:,:,7].max()<4
sleeves=points['fabric']>>2
assert sleeves.max()==8
points['fabric'] &= 3
collar=points['joint']==0
if study:
    assert set(points['fabric'][collar])=={0,2}
else:
    assert not collar.any() and not extra
    assert np.unique(tris).size==n
    assert (points['fabric']==1).sum()==15*145
    assert np.all(points['fabric'][:15*145]==1)
    assert (points['joint']==1).sum()>4000
    assert cloth==15*145+224  # pleats plus sleeves only
    assert np.allclose(keys[:,1],keys[:,2],atol=1e-5)  # eyes follow the hood
stars = points['fabric']==3
assert len(set(points['joint'][stars]))==7
tags = np.zeros(n+extra,int)
tags[:n] = points['fabric']
for i,(a,b) in enumerate(edges):
    assert tags[a]==tags[b]==1
    tags[n+i]=1
assert (tags[tris]==tags[tris][:,:1]).all()
def positions(frame):
    row = data[frame]
    p = points['xyz'].copy()
    p[:cloth]=row['cloth']/8192.
    k = row['keys'][points['joint'][cloth:]]
    q,v = k[:,3:6],p[cloth:]*k[:,7:]
    p[cloth:] = k[:,:3]+v+2*np.cross(q,np.cross(q,v)+k[:,6:7]*v)
    p[stars] += row['keys'][-1,:3]
    return p
if __name__=='__main__':
    rings=data['cloth'][:,:15*145].reshape(len(data),15,145,3)
    assert np.array_equal(rings[:,:,0],rings[:,:,-1])
    # Detect a detached train, or a sudden cloth jump at the loop boundary.
    assert np.ptp(rings[:,13,:,0].astype(float)/8192,axis=1).max()<1.26
    offset=0
    for name,count in zip(names,counts):
        p=np.stack([positions(i) for i in range(offset,offset+count)])
        assert np.isfinite(p).all() and abs(p).max()<6
        assert np.max(np.ptp(p,axis=0))>.005
        print(name,count,'Z',round(float(p[:,:,2].min()),3),round(float(p[:,:,2].max()),3))
        if name in ('idle','walk','run'):
            assert data[offset].tobytes()==data[offset+count-1].tobytes()
            assert abs(np.diff(p[:,:15*145],axis=0)).max()<.035
        if name in ('walk','run'):
            # Check the moving skinned hem, not the old invisible soles.
            fast=name=='run'
            hem=p[:,13*145:14*145]
            clearance=float(p[:,:,2].min())+(.22 if fast else .14)-.024
            trail=hem[:,:,1].mean(axis=1)
            assert trail.min()>(.44 if fast else .20)
            assert clearance>(.18 if fast else .10)
            assert np.ptp(keys[offset:offset+count,-1,0])<.001
            print('glide',name,'minimum clearance',round(clearance,3))
        if name=='dodge':
            assert np.ptp(p[:,:cloth,0].mean(axis=1))<.65
        offset+=count
    for arm in range(2):
        cuff = np.flatnonzero(sleeves==4*(arm+1))
        assert len(cuff)==8 and max(cuff)<cloth
        target=np.array([.108 if arm else -.108,.015,.965 if arm else 1.53])
        k=keys[:,-2,:]
        q=k[:,3:6]
        wrist=k[:,:3]+target+2*np.cross(q,np.cross(q,target)+k[:,6:7]*target)
        gap=np.linalg.norm(wrist-data['cloth'][:,cuff].mean(axis=1)/8192,axis=1)
        print('cuff',arm,'max gap before correction',gap.max())
        assert gap.max()<.012
    config=(root/'Config/DefaultGame.ini').read_text()
    assert all(f'Path="{folder}"' in config for folder in ('Motions','Atelier','/Game/Fleet'))
    assert 'id==7?FString(TEXT("Reaper"))' in (root/'Source/Sillage/AtelierUI.inl').read_text(encoding='utf8')
    assert 'hero7.vr3' in (root/'Source/Sillage/VoidReaper.inl').read_text(encoding='utf8')
    assert (root/'Content/Fleet/M_Tidelands.uasset').exists()
    from PIL import Image
    with Image.open((art or root/'Content/Atelier')/'Reaper.png') as im:
        assert im.size==(780,780) and im.mode=='RGBA'
        x,y,r,d=im.getbbox()
        assert 0<x<r<780 and 0<y<d<780 and 680<=d<=705
    print('VR03 OK',offset,'samples',n+extra,'vertices',faces,'triangles')
