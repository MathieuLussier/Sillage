"""Sillage actor interchange. Executed by Blender, never by the Windows game."""
from pathlib import Path
import struct, math, re, os
import bpy
from mathutils import Matrix

ROOT=Path(__file__).resolve().parent
BONES=64
def pigment(m):
    raw=re.search(r'([0-9a-fA-F]{6})(\+*)',m.name)
    if raw:
        return (*bytes.fromhex(raw[1]),float(m.get("glow",len(raw[2]))))
    return (*(min(255,max(0,round(255*(1.055*c**(1/2.4)-.055 if c>.00313 else c*12.92)))) for c in m.diffuse_color[:3]),float(m.get("glow",0)))

def paint(materials):
    # Look up by the shared image name first. Remapping to a relative
    # Blender path would defeat check_existing in the next rig's export.
    im=bpy.data.images.get('MotionPaint.png')
    if im is None:im=bpy.data.images.load(str(ROOT/'MotionPaint.png'),check_existing=True)
    im.filepath='//MotionPaint.png'
    for m in materials:
        if not m.node_tree: continue
        nodes=m.node_tree.nodes
        shader=next((n for n in nodes if n.type=='BSDF_PRINCIPLED'),None)
        if not shader or shader.inputs['Base Color'].is_linked:continue
        brush=nodes.new('ShaderNodeTexImage')
        brush.image=im;brush.location=(-850,340)
        blend=nodes.new('ShaderNodeMixRGB');blend.blend_type='MULTIPLY'
        blend.inputs[0].default_value=1
        blend.inputs[1].default_value=tuple(c*2 for c in m.diffuse_color[:3])+(1,)
        blend.location=(-530,340)
        m.node_tree.links.new(brush.outputs[0],blend.inputs[2])
        m.node_tree.links.new(blend.outputs[0],shader.inputs['Base Color'])

def export(code,rig,objects,actions,*,project=None,samples=None):
    """All coordinates in rest armature space, in metres. Preserve UV seams.
    Local deltas use the model axes, multiply by the animated parent at runtime.
    Unlike matrix_basis, this also bakes constraints and custom bone axes.
    """
    assert code.isascii() and code.isalnum()
    if code.startswith('hero') and (project or ROOT.parent).resolve()==Path(__file__).resolve().parents[1]:
        raise ValueError("Pour installer un héros, passer par Tools/Motion.ps1 -FromBlender -HeroesOnly")
    geo=(project/'Art' if project else ROOT)/'Rigs'
    geo.mkdir(parents=True,exist_ok=True)
    clips=(project or ROOT.parent)/'Content'/'Motions'
    clips.mkdir(parents=True,exist_ok=True)
    bones=list(rig.data.bones)
    indices={bone.name:i for i,bone in enumerate(bones)}
    assert 0<len(bones)<=BONES
    mats=set()
    body=bytearray()
    total=0
    minimum=10000
    for obj in objects:
        if obj.type!='MESH':continue
        mesh=obj.data
        mesh.calc_loop_triangles()
        xform=rig.matrix_world.inverted()@obj.matrix_world
        groups={g.index:indices[g.name] for g in obj.vertex_groups if g.name in indices}
        coords=[]
        for v in mesh.vertices:
            weights=sorted(((g.weight,groups[g.group]) for g in v.groups if g.weight>1e-6 and g.group in groups),reverse=True)
            assert 1<=len(weights)<=4,(code,obj.name,v.index,weights)
            norm=sum(w for w,_ in weights)
            assert abs(norm-1)<.002,(code,obj.name,v.index,norm)
            weights+=[(0,0)]*(4-len(weights))
            p=xform @ v.co;minimum=min(minimum,p.z)
            coords.append((p,struct.pack('<4B4f',*(ix for _,ix in weights),*(w/norm for w,_ in weights))))
        uv=mesh.uv_layers.active
        assert uv and mesh.loop_triangles,(code,obj.name)
        colors={i:pigment(m) for i,m in enumerate(mesh.materials) if m}
        mats.update(m for m in mesh.materials if m)
        for tri in mesh.loop_triangles:
            col=colors[tri.material_index]
            body+=struct.pack('<4Bf',*col[:3],255,col[3])
            for loop in tri.loops:
                p,weights=coords[mesh.loops[loop].vertex_index]
                u,v=uv.data[loop].uv
                assert math.isfinite(u+v)
                body+=struct.pack('<5f',*p,u,1-v)+weights
            total+=1
    assert len(body)==128*total and total>0
    if project is None:paint(mats)  # les scènes autonomes restent en lecture seule
    out=bytearray(struct.pack('<4sIIIf',b'SKA1',len(bones),len(actions),total,minimum))
    for bone in bones:
        parent=indices[bone.parent.name] if bone.parent else -1
        assert parent<indices[bone.name] and len(bone.name.encode())<48
        out+=struct.pack('<48si6f',bone.name.encode(),parent,*bone.head_local,*bone.tail_local)
    ctx=bpy.context
    sc=ctx.scene;frame=sc.frame_current
    tr=rig.animation_data_create()
    old=tr.action
    nla=tr.use_nla;tr.use_nla=False
    inv=[b.matrix_local.inverted() for b in bones]
    try:
        for key,act in actions.items():
            assert len(key)<24 and key.isascii()
            tr.action=act
            if len(act.slots)==1:
                tr.action_slot=act.slots[0]
            lo,hi=act.frame_range
            duration=(hi-lo)*sc.render.fps_base/sc.render.fps
            count=max(3,min(49,1+int(math.ceil(hi-lo))))
            if samples is not None:
                count=samples[key]
                assert 3<=count<=121,(code,key,count)
            out+=struct.pack('<24sIf',key.encode(),count,duration)
            previous=[None]*len(bones)
            for j in range(count):
                t=lo+(hi-lo)*j/(count-1)
                sc.frame_set(math.floor(t),subframe=t-math.floor(t))
                evaluated=rig.evaluated_get(ctx.evaluated_depsgraph_get())
                delta=[evaluated.pose.bones[b.name].matrix@inv[i] for i,b in enumerate(bones)]
                for i,b in enumerate(bones):
                    d=delta[i]
                    if b.parent:d=delta[indices[b.parent.name]].inverted_safe()@d
                    p,q,s=d.decompose()
                    if previous[i] and q.dot(previous[i])<0:q.negate()
                    previous[i]=q.copy()
                    data=(*p,q.x,q.y,q.z,q.w,*s)
                    assert all(math.isfinite(v) for v in data),(code,key,b.name,t)
                    out+=struct.pack('<10f',*data)
    finally:
        tr.action=old;tr.use_nla=nla;sc.frame_set(frame)
    for path,data in [(geo/(code+'.tri'),struct.pack('<4sII',b'SKM1',len(bones),total)+body),(clips/(code+'.pose'),out)]:
        tmp=path.with_suffix('.part');tmp.write_bytes(data);tmp.replace(path)
    print('MOTION',code,len(bones),'bones',len(actions),'clips',total,'triangles',len(out),'bytes',flush=True)
