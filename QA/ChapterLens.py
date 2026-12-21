"""Measure the rise silhouette from the actual SKM1/SKA1 files on disk.

All variants are read without setting a vote. This is a projection test.
No hiding, legibility, lighting or artistic approval is inferred from it.
"""
from pathlib import Path
from struct import unpack_from
import argparse,json,hashlib,math
import numpy as np
HERE=Path(__file__).resolve().parents[1]
STUDIO=HERE/'Local/Phase6/Plastique'
SCALE=1.85*1.12

def corners(src,count,faces):
    assert unpack_from('<4sII',src)==(b'SKM1',count,faces)
    assert len(src)==12+128*faces
    triples=np.frombuffer(src,np.uint8,offset=12).reshape(faces,128)
    vertices=np.ascontiguousarray(triples[:,8:]).reshape(-1,40)
    # Ignore UV seams but keep all weights, including joints with weight zero.
    v=np.unique(np.column_stack((vertices[:,:12],vertices[:,20:])),axis=0)
    pos=np.ascontiguousarray(v[:,:12]).view('<f4')
    bone=v[:,12:16].copy()
    wt=np.ascontiguousarray(v[:,16:]).view('<f4')
    assert np.isfinite(pos).all() and np.isfinite(wt).all()
    assert np.all(wt>=0) and np.allclose(wt.sum(axis=1),1,atol=.0001)
    assert bone.max()<count
    return pos,bone,wt

def animation(blob,name):
    magic,count,n,faces,low=unpack_from('<4sIIIf',blob)
    assert magic==b'SKA1' and 1<=count<=64 and 1<=n<=12 and math.isfinite(low)
    parent=[]
    for j in range(count):
        k=unpack_from('<i',blob,20+j*76+48)[0]
        assert -1<=k<j
        parent.append(k)
    start=20+76*count
    target=None
    for i in range(n):
        label,steps,duration=unpack_from('<24sIf',blob,start)
        start+=32
        assert 2<=steps<=121 and duration>0
        if label.split(b'\0')[0].decode()==name:
            target=np.frombuffer(blob,'<f4',steps*count*10,offset=start).reshape(steps,count,10).astype('d')
        start+=40*steps*count
    assert start==len(blob) and target is not None
    return parent,target,faces

def matrices(parents,clip):
    xyz=clip[:,:,:3]
    q=clip[:,:,3:7]
    assert np.allclose(np.linalg.norm(q,axis=-1),1,atol=.0002)
    x,y,z,w=np.moveaxis(q,-1,0)
    rot=np.stack([1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),
                  2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),
                  2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)],axis=-1).reshape(*q.shape[:2],3,3)
    linear=rot*clip[:,:,None,7:]
    tr=xyz.copy()
    for j,k in enumerate(parents):
        if k<0:continue
        tr[:,j]=tr[:,k]+(linear[:,k]@tr[:,j,:,None]).squeeze(-1)
        linear[:,j]=linear[:,k]@linear[:,j]
    return linear,tr

def silhouette(root,code,action='rise'):
    meta=json.loads((root/(code+'.json')).read_text('utf8'))
    raw={}
    for path,digest in meta['exports'].items():
        data=(root/path).read_bytes()
        assert hashlib.sha256(data).hexdigest()==digest,(code,path)
        raw[Path(path).suffix]=data
    parents,moves,faces=animation(raw['.pose'],action)
    v,ids,weights=corners(raw['.tri'],len(parents),faces)
    basis,centres=matrices(parents,moves)
    placed=np.zeros((len(moves),len(v),3))
    for j in range(4):
        take=weights[:,j]>0
        joint=ids[take,j]
        bent=(basis[:,joint]@v[take,:,None]).squeeze(-1)
        placed[:,take]+=(bent+centres[:,joint])*weights[take,j,None]
    assert np.isfinite(placed).all()
    return placed*SCALE

def outlines():
    rows={}
    for i in range(12):
        slug=f'arcB{i+1:02d}'
        observed=[]
        for letter in (2,3,4):
            body=silhouette(STUDIO/f'E{letter}',slug)
            radius=np.linalg.norm(body[:,:,:2],axis=-1)
            observed.append((radius.max(),body[:,:,2].min(),body[:,:,2].max(),len(body)))
        rows[slug]=[float(max(m[0] for m in observed)),float(min(m[1] for m in observed)),
                    float(max(m[2] for m in observed)),int(sum(m[3] for m in observed))]
    return rows

def margins(rows):
    output=[]
    for name,(radius,lo,hi,frames) in rows.items():
        feet={unpack_from('<i',(STUDIO/f'E{n}/Content/Motions/{name}.sole').read_bytes(),8)[0] for n in (2,3,4)}
        assert len(feet)==1 and frames>=6
        output.append((math.ceil(10*(radius+.15))/10,math.floor(10*(lo-.12))/10,math.ceil(10*(hi+.38))/10,feet=={0}))
    return output

def header(rows):
    out=['// QA/ChapterLens.py. Metres, relative to the feet, before elevation.',
         'constexpr FRiseExtent ChapterBounds[]={']
    for a,b,c,d in margins(rows):
        out.append('    {%.1f,%.1f,%.1f,%s},'%(a,b,c,str(d).lower()))
    out+=['};','static_assert(sizeof(ChapterBounds)/sizeof(ChapterBounds[0])==flight::ChapterEntries);']
    return chr(10).join(out)+chr(10)

def verify(rows):
    # Approximate the visible body by circular rings at both extremes.
    # The fit uses front/back analytical limits. Project 64 real azimuths
    # separately to check the result, including the letterbox and subtitle.
    def smooth(a,b,t):
        x=np.clip((t-a)/(b-a),0,1)
        return x*x*(3-2*x)
    t=np.arange(181)/60.
    turn=smooth(.27,2.81,t)
    cover=smooth(0,.49,t)*(1-smooth(2.39,3.,t))
    reveal=smooth(.02,.89,t)*(1-smooth(2.03,2.96,t))
    angle=np.arange(64)*np.pi/32
    views=0;minimum=1;missed=0;peak=0
    for (rad,low,high,samples),(R,L,H,fly) in zip(rows.values(),margins(rows)):
        lift=1.69*(1-smooth(.29,1.64,t))*fly
        z0=(L+H)*.5+lift
        for reduced in (False,True):
            pitch=np.deg2rad(-55+reveal*(13 if reduced else 34+turn*10))
            sn=np.sin(pitch);cs=np.cos(pitch)
            for aspect in (4/3,1.6,16/9,21/9):
                safe=.456+(.288*min(1,aspect/1.778)-.456)*cover
                width=.452*aspect
                for offset,side in ((15.7,1.1),(8.,8.9),(0.,-11.),(-6.,0.)):
                    lead=.36*(1-smooth(2.17,3.45,t))
                    blend=1-(1-lead)*(1-reveal)
                    hx=offset*(1.-blend);hy=side*(1.-blend)
                    hz=.52*(1-blend)+z0*blend
                    h=(22.+(11.2-2.5*turn-22.)*reveal)*max(1,1.62/aspect)
                    want=h.copy()
                    for x in (-R,R):
                        for z in (L+lift-hz,H+lift-hz):
                            depth=32.+(x+hx)*cs+z*sn
                            want=np.maximum(want,32./depth*np.maximum(
                                np.abs(-(x+hx)*sn+z*cs)/safe,(np.abs(hy)+R)/width))
                    peak=max(peak,want.max())
                    for z in (low,high):
                        dx=hx[:,None]+rad*np.cos(angle)
                        dy=hy[:,None]+rad*np.sin(angle)
                        dz=(z+lift-hz)[:,None]
                        d=32+dx*cs[:,None]+dz*sn[:,None]
                        assert np.min(d)>1
                        v=np.abs(-sn[:,None]*dx+cs[:,None]*dz)*32/d
                        u=np.abs(dy)*32/d
                        missed+=int(((v>h[:,None]*safe[:,None])|(u>h[:,None]*width)).sum())
                        margin=np.minimum(safe[:,None]-v/want[:,None],width-u/want[:,None])
                        minimum=min(minimum,margin.min())
                        views+=len(t)*len(angle)
    assert minimum>.0 and missed>0 and math.isfinite(peak)
    print(f'PASS projection {views} points, {missed} outside with preset only, gap={minimum:.5f}, peak={peak:.2f} m')
    print('Synthetic rings from 36 exported studies. No UE view or human judgement.')

def main():
    opts=argparse.ArgumentParser()
    opts.add_argument('--bounds',action='store_true')
    opts.add_argument('--write',action='store_true')
    args=opts.parse_args()
    rows=outlines()
    for k,(radius,lo,hi,frames) in rows.items():
        print(f'{k} r={radius:.3f} m z={lo:.3f}..{hi:.3f} m samples={frames}')
    if args.bounds:return
    source=HERE/'Source/Sillage/ChapterBounds.inl'
    data=header(rows)
    if args.write:
        if source.exists() and not source.read_text('utf8').startswith('// QA/ChapterLens.py.'):
            raise FileExistsError(source)
        source.write_text(data,encoding='utf8',newline=chr(10))
    assert source.read_text('utf8')==data
    verify(rows)
if __name__=='__main__':main()
