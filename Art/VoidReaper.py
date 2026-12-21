"""Export the approved R3 gestures for the runtime vertex mesh, without editing either rig."""
from pathlib import Path
import json, struct, math
import bpy
import numpy as np
from mathutils import Vector, Matrix

base = Path(__file__).resolve().parents[1]
source = base/'docs/art/VoidReaper-R3/Gestes'
assert Path(bpy.data.filepath).resolve() == source/'Gestes.blend'
scene = bpy.context.scene
scene.frame_set(1)
root = scene.objects['Void Reaper']
# EClip order, removing the film's holds and repeated takes.
clips = dict(idle=0, walk=0, run=0, attack=7, cast=10, skill=10, guard=7,
             dodge=10, hit=9, death=11, rise=0)
segments = {k:(a,b) for k,a,b in json.loads((source/'Sequence.json').read_text())}
folder = base/'Content/Motions'
counts = {}
with (folder/'hero7.pose').open('rb') as f:
    tag,bones,n,_,_ = struct.unpack('<4siiif', f.read(20))
    assert tag == b'SKA1'
    f.seek(76*bones,1)
    for _ in range(n):
        name,count,duration = struct.unpack('<24sif',f.read(32))
        counts[name.rstrip(b'\0').decode()] = count
        f.seek(40*bones*count,1)
assert counts.keys() == clips.keys()
# Linear UNorm colours. Keep near-black surfaces distinct at eight bits.
palette = dict(black='160e22', Nebuleuse='170c22', Ombre='271335', coal='24162f',
               pink='ff7bf6',spark='ff64df',white='ffe6ff', iris='422556',fold='311946',
               hem='74278a',shadow='080411',rose='ff167e',grip='493151',gold='ffcb72',
               amber='c08040',rim='5f2383',mid='822bbd',purple='c45aff',violet='8f30e6',am='c34eff')
def colour(name,normal):
    s = np.array(bytes_to_rgb[name])/255.
    power = 1 if name in ('pink','spark','rose','white','gold','purple','am') else .76+.35*normal.z-.15*normal.y
    return np.clip(np.rint((s**2.2)*power*290),0,255).astype('u1')
bytes_to_rgb = {name:list(bytes.fromhex(c)) for name,c in palette.items()}
objects = [o for o in scene.objects if o.type=='MESH']
dynamic = [o for o in objects if o.data.shape_keys]
assert len(dynamic)==2
rigid = [o for o in objects if o not in dynamic]
# Use the same rigid transform for both gloves and the shaft.
staff = scene.objects['Faux · prise']
def joint(o):
    return staff if o.parent==staff and not o.name.startswith('Poussière') else o
joints = list(dict.fromkeys(map(joint,rigid)))
stars = [j for j in joints if j.parent==scene.objects['Couronne']]
assert len(stars)==7
# The film rotates the halo with the turntable. Store offsets from the hood
# instead, so the game camera can orient the arc for each player.
def matrix(j):
    if j in stars:
        return Matrix.Translation((0,0,-1.934)) @ j.matrix_local
    return root.matrix_world.inverted() @ j.matrix_world
head = scene.objects['Capuche']
joints.remove(staff)
joints.extend([staff,head])
assert joints[0].name=='Camail'  # VR03 joint zero, shared with the material
deps = bpy.context.evaluated_depsgraph_get()
vertices,triangles,tracks,materialNames = [],[],[],[]
for o in dynamic+rigid:
    m = o.evaluated_get(deps).data
    m.calc_loop_triangles()
    transform = (root if o in dynamic else joint(o)).matrix_world.inverted() @ o.matrix_world
    group = 255 if o in dynamic else joints.index(joint(o))
    lookup,indices = {},[]
    for tri in m.loop_triangles:
        name = m.materials[tri.material_index].name
        flags = {'Nebuleuse':1,'Ombre':2}.get(name,0)
        if o.name=='Camail' and name in ('iris','fold'): flags=2
        if o in stars: flags=3
        face=[]
        for i in tri.vertices:
            v = m.vertices[i]
            key = (tuple(round(x,6) for x in v.co),name)
            if key not in lookup:
                lookup[key]=len(vertices)
                indices.append(i)
                # Four rings of each forearm follow the interpolated shaft.
                # Encode the side and ring above the two material bits.
                sleeve = 0
                if o.name == 'Manches':
                    assert len(m.vertices)==512
                    arm,slot=divmod(i,256)
                    if slot>=120:
                        ring,corner=divmod(slot-120,32)
                        rank=min(4,ring+int(corner%4 in (2,3)))
                        if rank: sleeve=4*arm+rank
                materialNames.append(name)
                vertices.append((*tuple(transform @ v.co),*colour(name,v.normal),flags+4*sleeve,group))
            face.append(lookup[key])
        if len(set(face))==3: triangles.append(face)
    if o in dynamic: tracks.append((o,indices,len(m.vertices)))
nd = sum(len(t[1]) for t in tracks)
# Refine the large skirt panels for the moving nebula. Midpoints are evaluated
# after pose mixing and need no per-frame storage.
pairs=[]
for level in range(2):
    edges={}
    def midpoint(a,b):
        edge=tuple(sorted((a,b)))
        if edge not in edges:
            edges[edge]=len(vertices)+len(pairs)
            pairs.append(edge)
        return edges[edge]
    refined=[]
    for a,b,c in triangles:
        if a>=len(vertices) or vertices[a][6]==1:
            x,y,z=midpoint(a,b),midpoint(b,c),midpoint(c,a)
            refined.extend(((a,x,z),(x,b,y),(z,y,c),(x,y,z)))
        else: refined.append((a,b,c))
    triangles=refined
out=bytearray(struct.pack('<4s5I11I',b'VR03',len(vertices),nd,len(joints),len(triangles),len(pairs),*(counts[k] for k in clips)))
for v in vertices: out.extend(struct.pack('<3f5B',*v))
out.extend(np.asarray(triangles,dtype='<i4').tobytes())
out.extend(np.asarray(pairs,dtype='<i4').tobytes())
for k,pre in clips.items():
    start,end=segments[k]
    assert start+pre+counts[k]-1<=end
    for i in range(counts[k]):
        # A spectral glide has no alternating support. Both speeds are
        # authored from the same quiet grip, never the old walking skeleton.
        glide=k in ('walk','run')
        fast=k=='run'
        phase=math.tau*i/(counts[k]-1)
        scene.frame_set(1 if glide else start+pre+i)
        pivot=Vector((0,0,1.17))
        angle=(.114 if fast else .046)+.009*math.sin(phase)
        lean=Matrix.Translation(pivot) @ Matrix.Rotation(angle,4,'X') @ Matrix.Translation(-pivot)
        for j in joints:
            m=matrix(j)
            if glide and j not in stars: m=lean @ m
            t,q,s=m.decompose()
            assert max(s)-min(s)<.001
            out.extend(struct.pack('<8f',*t,q.x,q.y,q.z,q.w,s.x))
        for o,indices,n in tracks:
            v=o.evaluated_get(deps).data.vertices
            points=np.empty(n*3,dtype='f')
            v.foreach_get('co',points)
            mat=np.asarray(root.matrix_world.inverted() @ o.matrix_world)
            pos=points.reshape(-1,3)[indices]@mat[:3,:3].T+mat[:3,3]
            if glide:
                transform=np.asarray(lean)
                rotated=pos@transform[:3,:3].T+transform[:3,3]
                if o.name=='Manches':
                    pos=rotated
                else:
                    # The front clears the ground and the hem trails behind.
                    # Rigid shoulders and both cuffs stay in the same space.
                    hem=np.clip(1-pos[:,2]/1.29,0,1)**2
                    rotated[:,1]+=hem*((.32 if fast else .145)+.031*np.cos(phase+pos[:,0]*3))
                    rotated[:,2]+=hem*(.045 if fast else .023)*(1+.51*np.sin(phase-pos[:,0]*4))
                    pos=rotated
            assert np.max(np.abs(pos))<3.99
            out.extend(np.rint(pos*8192).astype('<i2').tobytes())

# The film has cuts. The runtime repeats locomotion, so close the fabric,
# crown and particles across the seam without retiming the body or the cut.
layout=np.dtype([('keys','<f4',(len(joints),8)),('cloth','<i2',(nd,3))])
rows=np.frombuffer(out,dtype=layout,offset=len(out)-sum(counts.values())*layout.itemsize)
offset=0
for name in ('idle','walk','run'):
    seq=rows[offset:offset+counts[name]]
    first,last=seq[0],seq[-1]
    if name in ('walk','run'):
        seq[-1]=first
        offset+=counts[name]
        continue
    cloth_delta=first['cloth'].astype(float)-last['cloth']
    for j in range(1,7):
        t=j/7
        weight=t*t*(3-2*t)
        row=seq[-8+j]
        row['cloth']=np.rint(row['cloth']+weight*cloth_delta)
        for idx,o in enumerate(joints):
            if o in stars or o.name.startswith('Poussière'):
                key=row['keys'][idx]
                key[:3]+=weight*(first['keys'][idx,:3]-key[:3])
                key[7]+=weight*(first['keys'][idx,7]-key[7])
    seq[-1]=first
    offset+=counts[name]
print('VR03',len(vertices),nd,len(joints),len(triangles),len(pairs),len(out))
import runpy, sys
staging=base/'Local/ReaperPixel/Integration'
staging.mkdir(parents=True,exist_ok=True)
# Retain the intermediate poses for reproducing the historical comparisons.
(staging/'R3.vr3').write_bytes(out)
cut=runpy.run_path(str(base/'Art/ReaperCut.py'))
packed,pos,faces,materials=cut['fit'](out,rows,materialNames,clips)
(staging/'hero7.vr3').write_bytes(packed)

# Preserve the old rig's generated portrait for legacy comparisons. Match
# the 89% foot line and the central face crop used throughout the UI.
scene.frame_set(1)
cut['portrait_mesh'](scene,pos,faces,materials)
root.animation_data_clear()
root.matrix_world=Matrix.Identity(4)
for name in ('Nebuleuse','Ombre'):
    clock=bpy.data.materials[name].node_tree.nodes['Courant'].outputs[0]
    clock.driver_remove('default_value')
    clock.default_value=0.
cam=scene.camera
cam.animation_data_clear()
cam.data.animation_data_clear()
cam.data.ortho_scale=4.06
target=Vector((-.04,0,1.67))
eye=Vector((-.12,-1,.115)).normalized()
cam.location=target+eye*30
cam.rotation_euler=(-eye).to_track_quat('-Z','Y').to_euler()
scene.render.resolution_x=scene.render.resolution_y=780
scene.render.film_transparent=True
scene.cycles.samples=40
portrait=staging/'Reaper.png'
scene.render.filepath=str(portrait)
bpy.ops.render.render(write_still=True)
runpy.run_path(str(base/'Art/HeroPortrait.py'))['remove_stamps'](portrait)
if '--stage-only' not in sys.argv:
    for src,dst in ((staging/'hero7.vr3',folder/'hero7.vr3'),(portrait,base/'Content/Atelier/Reaper.png')):
        if not dst.exists() or src.read_bytes()!=dst.read_bytes():
            dst.write_bytes(src.read_bytes())
