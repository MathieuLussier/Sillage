"""Fit the approved clean silhouette to every VR03 action in Blender."""
from pathlib import Path
import runpy, struct
import numpy as np
import bpy, bmesh
from mathutils import Quaternion

root=Path(__file__).resolve().parents[1]
Cut=runpy.run_path(str(root/'docs/art/ReaperPixel/Spectre.py'))['Cut']
point_type=np.dtype([('xyz','<3f'),('rgb','3u1'),('fabric','u1'),('joint','u1')])

def fit(raw,rows,slots,clips):
    _,n,cloth,joints,faces,extra,*counts=struct.unpack_from('<4s5I11I',raw)
    source=np.frombuffer(raw,point_type,n,68)
    tri=np.frombuffer(raw,'<i4',faces*3,68+17*n).reshape(-1,3)
    assert cloth==639 and len(slots)==n and len(rows)==sum(counts)
    tags=np.zeros(n+extra,int)
    tags[:n]=source['fabric']&3
    dye=np.zeros((n+extra,3))
    dye[:n]=source['rgb']/255
    cut=Cut(source,tri,tags,dye,clean=True)
    # The hood is authored in the head bone's local space. The sleeves
    # remain dynamic and keep their original correction weights.
    rest=np.zeros((n+extra,3))
    rest[:n]=source['xyz']
    rest[:cloth]=rows[0]['cloth']/8192
    xyz,mask,rgb=cut.build(rest,0.,0.,0.)
    first=n+extra
    skirt=np.flatnonzero((mask==1)&(np.arange(len(mask))>=first))
    assert len(skirt)==145*15 and skirt[-1]==len(mask)-1
    hood=np.arange(first,skirt[0])
    # Remove collapsed lining triangles at the two ends of the opening.
    faces=cut.indices
    a,b,c=xyz[faces].transpose(1,0,2)
    nonzero=np.linalg.norm(np.cross(b-a,c-a),axis=1)>1e-10
    faces=faces[(faces[:,0]<first)|nonzero]
    used=np.unique(faces)
    original=used[used<n]
    sleeves=original[original<cloth]
    rigid=original[original>=cloth]
    assert len(sleeves)==224 and not (source['joint'][rigid]==0).any()
    order=np.r_[skirt,sleeves,rigid,np.intersect1d(used,hood)]
    assert np.array_equal(np.sort(order),used)
    nd=len(skirt)+len(sleeves)
    remap=np.full(len(xyz),-1,'<i4')
    remap[order]=np.arange(len(order))
    tri=remap[faces]
    points=np.zeros(len(xyz),point_type)
    points['xyz']=xyz
    points['rgb']=np.clip(np.rint(rgb*255),0,255).astype('u1')
    points['fabric']=mask
    points['joint'][hood]=1
    points['joint'][skirt]=255
    points[:n]=source
    points=points[order]
    assert len(points)<12000 and len(tri)<30000 and tri.min()==0
    assert (points['joint'][:nd]==255).all()
    # Do not retain the former skirt refinement edges. Each pleat already
    # has its own vertices and is sampled on every action frame.
    out=bytearray(struct.pack('<4s5I11I',b'VR03',len(points),nd,joints,len(tri),0,*counts))
    out.extend(points.tobytes())
    out.extend(tri.tobytes())
    off=0
    for name,count in zip(clips,counts):
        start=len(out)
        for i,row in enumerate(rows[off:off+count]):
            if name in ('idle','walk','run') and i==count-1:
                out.extend(out[start:start+joints*32+nd*6])
                continue
            rest[:cloth]=row['cloth']/8192
            # Periodic sway on locomotion. Other moves follow the chest
            # through the turn, with a gradual release towards the hem.
            phase=i/(count-1)*np.pi*2 if name in ('idle','walk','run') else i/30*2.08
            posed=cut.build(rest,phase/2.08,0.,0.,loop=name in ('idle','walk','run'))[0][skirt].reshape(15,145,3)
            if name not in ('idle','walk','run'):
                k=row['keys'][0]
                rot=np.asarray(Quaternion((k[6],*k[3:6])).to_matrix())
                delta=posed-posed[:,:-1].mean(1,keepdims=True)
                follow=np.clip((xyz[skirt,2].reshape(15,145,1)-.32)/1.13,0,1)
                posed+=(delta@rot.T-delta)*follow
            quantized=np.rint(posed*8192)
            assert np.isfinite(quantized).all() and abs(quantized).max()<32767
            out.extend(row['keys'].tobytes())
            out.extend(quantized.astype('<i2').tobytes())
            out.extend(row['cloth'][sleeves].tobytes())
        off+=count
    assert len(out)==68+17*len(points)+12*len(tri)+len(rows)*(32*joints+nd*6)
    print('VR03 clean',len(points),nd,len(tri),len(out))
    # Reconstruct the first pose for the shared portrait from the same cut.
    p=points['xyz'].copy()
    p[:nd]=np.frombuffer(out,'<i2',nd*3,68+17*len(points)+12*len(tri)+32*joints).reshape(-1,3)/8192
    k=rows[0]['keys'][points['joint'][nd:]]
    q,v=k[:,3:6],p[nd:]*k[:,7:]
    p[nd:]=k[:,:3]+v+2*np.cross(q,np.cross(q,v)+k[:,6:7]*v)
    p[points['fabric']==3]+=rows[0]['keys'][-1,:3]
    def material(i):
        if i<n:return slots[i]
        if mask[i]==1:return 'Nebuleuse'
        if mask[i]==2:return 'Ombre'
        return 'hem' if rgb[i,2]>.01 else 'shadow'
    return out,p,tri,[material(i) for i in faces[:,0]]

def portrait_mesh(scene,p,tri,materials):
    for o in scene.objects:
        if o.type=='MESH':o.hide_render=True
    mesh=bpy.data.meshes.new('Robe sans col')
    mesh.from_pydata(p.tolist(),[],tri.tolist())
    names,indices=np.unique(materials,return_inverse=True)
    for name in names:mesh.materials.append(bpy.data.materials[str(name)])
    mesh.polygons.foreach_set('material_index',indices.astype('i'))
    mesh.polygons.foreach_set('use_smooth',np.isin(names[indices],['Nebuleuse','Ombre']))
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    scene.collection.objects.link(bpy.data.objects.new('Portrait H7',mesh))
