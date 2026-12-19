"""Read back cooked-input data against the saved authoring scene.
blender -b Art/HeroRigs.blend -t 2 --python-exit-code 1 -P Art/HeroCheck.py
"""
import bpy
import json
import math
from mathutils import Matrix,Quaternion,Vector
from pathlib import Path
from struct import Struct

ART=Path(__file__).resolve().parent
GAME=ART.parent/'Content'/'Motions'
FILE=ART.parent/'Local'/'A16'/'HeroAudit'/'readback.json'
BONE=Struct('<48si6f')
CLIP=Struct('<24sIf')
SAMPLE=Struct('<10f')
CONTACT=Struct('<i6f')
VERTEX=Struct('<5f4B4f')

def close(a,b):
    return len(a)==len(b) and all(abs(x-y)<.000002 for x,y in zip(a,b))

def geometry(idx,names,faces):
    name=f'hero{idx}'
    buffer=(ART/'Rigs'/(name+'.tri')).read_bytes()
    assert buffer[:12]==Struct('<4sII').pack(b'SKM1',len(names),faces)
    offset=12
    for part in ('body','left','right','sword','guard'):
        obj=bpy.data.objects[part+str(idx)]
        mesh=obj.data
        uv=mesh.uv_layers.active.data
        for tri in mesh.loop_triangles:
            mat=mesh.materials[tri.material_index]
            token=mat.name.split()[1]
            assert buffer[offset:offset+8]==bytes.fromhex(token[:6])+Struct('<Bf').pack(255,token.count('+'))
            offset+=8
            for j in tri.loops:
                row=VERTEX.unpack_from(buffer,offset)
                offset+=VERTEX.size
                v=mesh.vertices[mesh.loops[j].vertex_index]
                assert close(row[:3],v.co)
                assert close(row[3:5],(uv[j].uv.x,1-uv[j].uv.y))
                source={obj.vertex_groups[g.group].name:g.weight for g in v.groups}
                actual={names[b]:w for b,w in zip(row[5:9],row[9:13]) if w>0}
                assert actual.keys()==source.keys() and close([actual[k] for k in source],source.values())
    assert len(buffer)==offset,(name,offset,len(buffer))

def validate(idx):
    name=f'hero{idx}'
    rig=bpy.data.objects[name]
    scene=bpy.context.scene
    source=(GAME/(name+'.pose')).read_bytes()
    magic,n,clips,faces,z=Struct('<4sIIIf').unpack_from(source)
    assert (magic,n,clips)==(b'SKA1',23,11) and abs(z)<.00001
    bones=[BONE.unpack_from(source,20+j*BONE.size) for j in range(n)]
    names=[row[0].rstrip(b'\0').decode('ascii') for row in bones]
    assert names==[b.name for b in rig.data.bones]
    inverse=[b.matrix_local.inverted() for b in rig.data.bones]
    for j,b in enumerate(rig.data.bones):
        assert bones[j][1]==(names.index(b.parent.name) if b.parent else -1)
        assert close(bones[j][2:5],b.head_local) and close(bones[j][5:8],b.tail_local)
    geometry(idx,names,faces)
    sole=(GAME/(name+'.sole')).read_bytes()
    walk,run,count=Struct('<ffI').unpack_from(sole)
    assert len(sole)==12+CONTACT.size*count and count==2
    stride=.82 if idx==1 else 1.
    assert close((walk,run),(1.06*stride,1.48*stride))
    pins=[CONTACT.unpack_from(sole,12+j*CONTACT.size) for j in range(count)]
    assert [names[p[0]] for p in pins]==['foot.L','foot.R']
    offset=20+n*BONE.size
    worst=0.
    drift=0.
    vertical=0.
    keys={}
    for _ in range(clips):
        label,frames,duration=CLIP.unpack_from(source,offset)
        offset+=CLIP.size
        key=label.rstrip(b'\0').decode('ascii')
        assert key not in keys
        keys[key]=frames
        action=bpy.data.actions[name+'.'+key]
        rig.animation_data.action=action
        start,end=action.frame_range
        assert abs(duration-(end-start)/scene.render.fps)<.00001
        if key in ('attack','cast','skill'):
            assert start+.4*(end-start)==action.pose_markers['contact'].frame
        origins={}
        for j in range(frames):
            phase=j/(frames-1)
            t=start+phase*(end-start)
            scene.frame_set(math.floor(t),subframe=t-math.floor(t))
            ev=rig.evaluated_get(bpy.context.evaluated_depsgraph_get())
            baked=[]
            for k,bone_name in enumerate(names):
                x,y,z,a,b,c,d,sx,sy,sz=SAMPLE.unpack_from(source,offset)
                offset+=SAMPLE.size
                m=Matrix.LocRotScale(Vector((x,y,z)),Quaternion((d,a,b,c)),Vector((sx,sy,sz)))
                parent=bones[k][1]
                baked.append(baked[parent]@m if parent>=0 else m)
                reference=ev.pose.bones[bone_name].matrix@inverse[k]
                worst=max(worst,max(abs(e) for row in baked[-1]-reference for e in row))
            if key in ('walk','run'):
                cycle=walk if key=='walk' else run
                for i,pin in enumerate(pins):
                    if phase<i*.5 or phase>(1+i)*.5:continue
                    for marker in (1,4):
                        p=baked[pin[0]]@Vector(pin[marker:marker+3])
                        p.x+=cycle*phase
                        origin=origins.setdefault((i,marker),p)
                        drift=max(drift,(p-origin).length)
                        vertical=max(vertical,abs(p.z))
    assert len(source)==offset
    assert worst<.00003 and drift<.00003 and vertical<.00003,(name,worst,drift,vertical)
    rig.animation_data.action=bpy.data.actions[name+'.idle']
    return dict(triangles=faces,clips=clips,export_samples=sum(keys.values()),
                max_matrix_coefficient_error=worst,stance_drift_mm=drift*1000,
                stance_vertical_mm=vertical*1000)

records={f'hero{i}':validate(i) for i in range(9)}
FILE.parent.mkdir(exist_ok=True,parents=True)
FILE.write_text(json.dumps(records,indent=2)+'\n')
print('HERO EXPORT',sum(v['export_samples'] for v in records.values()),'samples')
for name in ('max_matrix_coefficient_error','stance_drift_mm','stance_vertical_mm'):
    print(name,max(v[name] for v in records.values()))
