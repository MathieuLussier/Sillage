"""Projection des sommets animés dans le panneau d'armurerie (coordonnées sur 1 600 × 900).
Les marges excluent les commandes et les six emplacements. Le rendu reste à contrôler en jeu.
"""
from pathlib import Path
import math,struct
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
corner=np.dtype([('p','<f4',3),('uv','<f4',2),('bone','u1',4),('weight','<f4',4)])
facet=np.dtype([('color','u1',4),('glow','<f4'),('corner',corner,3)])

def track(hero):
    if hero==7:
        # R3 replaces the visible legacy mesh. Match the coordinate conversion in VoidReaper.
        from VoidReaper import positions,clips
        p=np.vstack([positions(i) for i in range(clips['idle'])])
        return (p[:,[1,0,2]]*np.array([-1,-1,1],dtype=np.float32)).T
    key=f'hero{hero}'
    data=(ROOT/f'Content/Motions/{key}.pose').read_bytes()
    magic,n,total,tri,floor=struct.unpack_from('<4sIIIf',data)
    assert magic==b'SKA1'
    parents=[struct.unpack_from('<i',data,20+i*76+48)[0] for i in range(n)]
    offset=20+n*76
    for _ in range(total):
        name,t,length=struct.unpack_from('<24sIf',data,offset)
        offset+=32
        if name.strip(b'\0')==b'idle':break
        offset+=t*n*40
    assert t==91 and name.strip(b'\0')==b'idle'
    keys=np.frombuffer(data,dtype='<f4',offset=offset,count=t*n*10).reshape(t,n,10)
    matrix=np.zeros((t,n,4,4),dtype=np.float32)
    p,q,s=keys[:,:,:3],keys[:,:,3:7],keys[:,:,7:]
    x,y,z,w=q.transpose(2,0,1)
    matrix[:,:,:3,0]=np.stack([1-2*y*y-2*z*z,2*(x*y+z*w),2*(x*z-y*w)],axis=-1)
    matrix[:,:,:3,1]=np.stack([2*(x*y-z*w),1-2*x*x-2*z*z,2*(y*z+x*w)],axis=-1)
    matrix[:,:,:3,2]=np.stack([2*(x*z+y*w),2*(y*z-x*w),1-2*x*x-2*y*y],axis=-1)
    matrix[:,:,:3,:3]*=s[:,:,None,:]
    matrix[:,:,:3,3]=p
    matrix[:,:,3,3]=1
    for i,k in enumerate(parents):
        if k>=0:matrix[:,i]=matrix[:,k]@matrix[:,i]
    corners=np.fromfile(ROOT/f'Art/Rigs/{key}.tri',offset=12,dtype=facet)['corner'].ravel()
    v=np.unique(corners[['p','bone','weight']])
    result=np.zeros((t,len(v),3),dtype=np.float32)
    for j in range(4):
        ids=v['bone'][:,j]
        for k in np.unique(ids):
            mask=(ids==k)&(v['weight'][:,j]>0)
            if not np.any(mask):continue
            mv=matrix[:,k,:3,:]
            xyz=(mv[:,:,:3]@v['p'][mask].T)+mv[:,:,3:4]
            result[:,mask]+=xyz.transpose(0,2,1)*v['weight'][mask,j][None,:,None]
    return result.reshape(-1,3).T

def project(xyz,yaw,size=1,shift=0):
    a,p=map(math.radians,(yaw,3.5))
    x,y,z=xyz
    f=(x*math.cos(a)-y*math.sin(a))*size
    r=(x*math.sin(a)+y*math.cos(a))*size+shift-4.03
    alt=size*z-1.035
    k=900/6.95*19.3/(19.3+f*math.cos(p)-alt*math.sin(p))
    u=800+k*r
    v=450-k*(f*math.sin(p)+alt*math.cos(p))
    return np.array([u.min(),u.max(),v.min(),v.max()])

def bounds(xyz,yaw,size,shift,extent):
    all_=np.stack([project(xyz,a,size,shift) for a in np.linspace(yaw-extent,yaw+extent,7)])
    return np.where([1,0,1,0],all_.min(axis=0),all_.max(axis=0))

def main():
    stage=(ROOT/'Source/Sillage/WindStage.cpp').read_text(encoding='utf-8-sig')
    table=stage.split('constexpr StudioPose studioPoses[]={',1)[1].split('};',1)[0]
    rows=[[float(v.removesuffix('f')) for v in row.strip()[1:-2].split(',')]
          for row in table.splitlines() if row.strip()]
    if len(rows)!=9:raise ValueError('Neuf cadrages attendus')
    for hero,(yaw,size,shift) in enumerate(rows):
        x0,x1,y0,y1=bounds(track(hero),yaw,size,shift,6)
        print(f'H{hero} · x {x0:.1f}…{x1:.1f} · y {y0:.1f}…{y1:.1f}')
        if x0<135 or x1>421 or y0<215 or y1>628:raise ValueError(f'Empiétement H{hero}')
    print('OK · 9 silhouettes × 91 poses × 7 angles de présentation')

if __name__=='__main__':main()
