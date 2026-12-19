"""Independent read-back of SKA1/SKM1 creature data. python -B Art/CreatureCheck.py.

Pictures, in-game foot locks and network clocks require separate tests. Here the
support metric checks the planted portion of every authored walk/run in metres
before terrain offsets, retiming and network reconciliation.
"""
from pathlib import Path
from struct import unpack_from
import os
import json
os.environ.setdefault('OPENBLAS_NUM_THREADS','1')
import numpy as np

ART=Path(__file__).resolve().parent
OUT=ART.parent/'Local'/'A16'/'FauneAudit'
GEO=np.dtype([('p','<f4',3),('uv','<f4',2),('bone','u1',4),('weights','<f4',4)])
FACE=np.dtype([('rgba','u1',4),('glow','<f4'),('tri',GEO,3)])


def transforms(delta,parents):
    x,y,z,w=delta[:,:,3:7].transpose(2,0,1)
    mat=np.zeros(delta.shape[:2]+(4,4))
    mat[:,:,0,0]=1-2*(y*y+z*z)
    mat[:,:,0,1]=2*(x*y-z*w)
    mat[:,:,0,2]=2*(x*z+y*w)
    mat[:,:,1,0]=2*(x*y+z*w)
    mat[:,:,1,1]=1-2*(x*x+z*z)
    mat[:,:,1,2]=2*(y*z-x*w)
    mat[:,:,2,0]=2*(x*z-y*w)
    mat[:,:,2,1]=2*(y*z+x*w)
    mat[:,:,2,2]=1-2*(x*x+y*y)
    mat[:,:,:3,3]=delta[:,:,0:3]
    mat[:,:,3,3]=1
    for i,parent in enumerate(parents):
        assert -1<=parent<i
        if parent>=0:mat[:,i]=mat[:,parent]@mat[:,i]
    return mat


def authoring_geometry():
    # Independent of the bind ranges in CreatureForms. A rigid replacement
    # may not discard a contour, pigment or light source of the originals.
    source={}
    for file in ('Fleet','Reliefs','Vault'):
        key=''
        for line in (ART/(file+'.txt')).read_text('ascii').splitlines():
            if line.startswith('mesh '):
                key=line.split()[1]
                if key.startswith('Regent'):key='regent'
            elif line and (key.startswith('foe') or key=='regent'):
                source.setdefault(key,[]).append(list(map(float,line.split())))
    return {key:np.array(values) for key,values in source.items()}


def assess(name,info,reference):
    raw=(ART.parent/'Content'/'Motions'/(name+'.pose')).read_bytes()
    geo=(ART/'Rigs'/(name+'.tri')).read_bytes()
    magic,count,clips,faces,min_z=unpack_from('<4sIIIf',raw)
    assert magic==b'SKA1' and 1<=count<=64 and 1<=clips<=11
    assert unpack_from('<4sII',geo)==(b'SKM1',count,faces)
    assert len(geo)==12+128*faces and info['triangles']==faces
    bones=[unpack_from('<48si6f',raw,20+76*i) for i in range(count)]
    names=[b[0].rstrip(b'\0').decode('ascii') for b in bones]
    assert set(names)==set(info['bones']) and len(set(names))==count
    mesh=np.frombuffer(geo,dtype=FACE,offset=12)
    assert np.isfinite(mesh['glow']).all()
    tri=mesh['tri']
    uv=tri['uv']
    assert uv.min()>=0 and uv.max()<=1
    xyz=tri['p'].astype(float)
    if name in reference:
        expected=reference[name]
        assert np.allclose(xyz.reshape(-1,9),expected[:,:9],atol=.000002,rtol=0),name
        assert np.array_equal(mesh['rgba'][:,:3],expected[:,9:12]),name
        assert np.allclose(mesh['glow'],expected[:,12],atol=.00001),name
    a,b,c=xyz.transpose(1,0,2)
    area=np.linalg.norm(np.cross(b-a,c-a),axis=1)
    u,v,w=uv.transpose(1,0,2).astype(float)
    surface=np.abs((v-u)[:,0]*(w-u)[:,1]-(v-u)[:,1]*(w-u)[:,0])
    assert area.min()>0 and surface.min()>0,(name,'collapsed face or UV')
    # Box projection loses at most sqrt(3) of area with one global scale.
    ratio=surface/area
    stretch=float(ratio.max()/ratio.min())
    assert stretch<1.75,(name,stretch)
    uv_min=float(uv.min())
    uv_max=float(uv.max())
    assert int(tri['bone'].max())<count
    assert np.allclose(tri['weights'].sum(axis=-1),1,atol=1e-5)
    assert np.isfinite(xyz).all() and np.isfinite(tri['weights']).all()
    assert np.all(tri['weights']>=0) and np.all(tri['weights']<=1)
    contacts=[]
    for foot in info['feet']:
        idx=names.index(foot)
        pts=xyz[(tri['bone'][:,:,0]==idx)&(tri['weights'][:,:,0]>.999)]
        assert len(pts)>0,(name,foot)
        bottom=pts[pts[:,2].argmin()]
        contacts.append((idx,np.r_[bottom,1.]))
    notes={}
    start=20+76*count
    for action in info['actions']:
        key,n,duration=unpack_from('<24sIf',raw,start)
        assert key.rstrip(b'\0').decode('ascii')==action and 3<=n<=49
        data=np.frombuffer(raw,offset=start+32,count=10*count*n,dtype='<f4').reshape(n,count,10)
        start+=32+40*n*count
        assert np.isfinite(data).all() and duration>0
        assert np.allclose(np.linalg.norm(data[:,:,3:7],axis=2),1,atol=.0005)
        assert np.max(np.abs(data[:,:,7:10]-1.))<.0002
        assert np.min((data[1:,:,3:7]*data[:-1,:,3:7]).sum(axis=2))>=-.00001
        m=transforms(data,[b[1] for b in bones])
        if action in ('idle','walk','run'):
            assert np.max(np.abs(m[0]-m[-1]))<.001,(name,action,'open loop')
        if action in ('walk','run') and contacts:
            cycle=info['stride_'+action]
            assert cycle>0
            phase=np.linspace(0.,1.,n)
            worst=0.
            ground=0.
            for j,(idx,p) in enumerate(contacts):
                pts=(m[:,idx]@p)[:,:3]
                pts[:,0]+=phase*cycle
                planted=pts[n//2:] if j%2 else pts[:n//2+1]
                worst=max(worst,float(np.linalg.norm(planted-planted[0],axis=1).max()))
                ground=max(ground,float(abs(planted[:,2]).max()))
            notes[action]=dict(drift_mm=round(1000*worst,4),floor_mm=round(1000*ground,4))
        if action in ('walk','run','attack','cast','guard','idle'):
            # A warning here may mean an authored robe or a long pole, not a
            # foot. Keep the offending group visible even when no feet exist.
            lifted=np.zeros((n,len(xyz)*3))
            for j in range(4):
                mask=tri['weights'][:,:,j].ravel()>0
                if not mask.any():continue
                vertices=xyz.reshape(-1,3)[mask]
                z=m[:,tri['bone'][:,:,j].ravel()[mask],2,:]
                lifted[:,mask]+=((vertices*z[:,:,:3]).sum(axis=2)+z[:,:,3])*tri['weights'][:,:,j].ravel()[mask]
            fr,corner=map(int,np.unravel_index(lifted.argmin(),lifted.shape))
            bone=names[tri['bone'].reshape(-1,4)[corner,0]]
            notes.setdefault(action,{}).update(low_mm=round(float(1000*lifted.min()),3),frame=fr+1,bone=bone)
    assert start==len(raw)
    return dict(faces=faces,bones=count,clips=clips,bytes=len(raw)+len(geo),rest_floor=min_z,
                uv_min=uv_min,uv_max=uv_max,area_ratio=stretch,checks=notes)


if __name__=='__main__':
    book=json.loads((ART/'CreatureCatalog.json').read_text())
    assert len(book)==40
    reference=authoring_geometry()
    assert len(reference)==26 and set(reference)<=set(book)
    check={name:assess(name,info,reference) for name,info in book.items()}
    OUT.mkdir(parents=True,exist_ok=True)
    (OUT/'validation.json').write_text(json.dumps(check,indent=2)+'\n')
    print('Tested',len(check),'creatures')
    print({key:sum(row[key] for row in check.values()) for key in ('bones','faces','clips','bytes')})
    for name,report in check.items():
        ground=book[name]['gait'] not in ('hop','fly','hover')
        for clip,v in report['checks'].items():
            # Local authoring constraints, not claims about UE/remote play.
            if 'drift_mm' in v:
                assert v['drift_mm']<.05 and v['floor_mm']<.05,(name,clip,v)
            if ground:assert v['low_mm']>=-5.,(name,clip,v)
    feet=[item for data in check.values() for item in data['checks'].values() if 'drift_mm' in item]
    print('Verified',len(reference),'original meshes,',len(feet),'support cycles')
    print('Worst planted drift / height, mm',max(row['drift_mm'] for row in feet),
          max(row['floor_mm'] for row in feet))
