"""Rebuild the creature file. Run from the project root:
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/CreatureRigs.py
Append -- --study foe0 foe4 regent for a local subset with no game writes.
"""
import bpy
import sys
import json
from pathlib import Path
from mathutils import Vector as V

ART=Path(__file__).resolve().parent
OUT=ART.parent/'Local'/'A16'/'FauneAudit'
OUT.mkdir(parents=True,exist_ok=True)
sys.dont_write_bytecode=True
sys.path.insert(0,str(ART))
from CreatureForms import Anatomy
from CreatureMotion import animate,stride
import MotionExport

palette={}


def pigment(rgb, glow):
    if (rgb,glow) not in palette:
        title=('Halo ' if glow else 'Pigment ')+bytes(rgb).hex()+'+'*int(glow)
        mat=bpy.data.materials.new(title)
        mat['glow']=float(glow)
        mat.use_nodes=True
        shader=mat.node_tree.nodes['Principled BSDF']
        col=tuple(((i/255+.055)/1.055)**2.4 if i>10 else i/3294.6 for i in rgb)+(1.,)
        mat.diffuse_color=col
        shader.inputs['Base Color'].default_value=col
        shader.inputs['Roughness'].default_value=.75
        if glow:
            shader.inputs['Emission Color'].default_value=col
            shader.inputs['Emission Strength'].default_value=glow
        palette[rgb,glow]=mat
    return palette[rgb,glow]


def armature(model,group):
    data=bpy.data.armatures.new(model.key)
    data.display_type='STICK'
    rig=bpy.data.objects.new(model.key,data)
    group.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.object.mode_set(mode='EDIT')
    for name,(parent,a,b) in model.bones.items():
        bone=data.edit_bones.new(name)
        bone.head=a;bone.tail=b
        if parent:bone.parent=data.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    rig['walk_metres']=stride(model,False)
    rig['run_metres']=stride(model,True)
    rig['contact_phase']=.4
    rig['locomotion']=model.gait
    return rig


def skin(model,rig,group):
    # Weld matching position AND weighting. Do not weld coincident weapon and
    # armour tips with different bindings or rely on incidental source order.
    indices={}
    polygons=[]
    material_ids={}
    material_for_face=[]
    assert len(model.groups)==len(model.tris)
    for (corners,rgb,glow),binding in zip(model.tris,model.groups):
        face=[]
        for p in corners:
            weights=binding(p) if callable(binding) else binding
            if isinstance(weights,str):weights=((weights,1.),)
            assert 1<=len(weights)<=4 and abs(sum(w for _,w in weights)-1.)<.0001
            assert all(b in model.bones and 0<w<=1 for b,w in weights)
            face.append(indices.setdefault((tuple(p),weights),len(indices)))
        assert len(set(face))==3,(model.key,face)
        polygons.append(face)
        material_for_face.append(material_ids.setdefault((rgb,glow),len(material_ids)))
    mesh=bpy.data.meshes.new(model.key+'.enamel')
    mesh.from_pydata([p for p,_ in indices],[],polygons)
    mesh.update()
    obj=bpy.data.objects.new(mesh.name,mesh)
    group.objects.link(obj)
    for rgb,glow in material_ids:mesh.materials.append(pigment(rgb,glow))
    for poly,index in zip(mesh.polygons,material_for_face):poly.material_index=index
    groups={name:obj.vertex_groups.new(name=name) for name in model.bones}
    for (_,weights),idx in indices.items():
        for bone,weight in weights:groups[bone].add([idx],weight,'REPLACE')
    # Object-local box islands with one common texel density, independent of
    # triangulation. Adjacent faces of the same orientation share UV positions.
    # Deliberate overlap: each creature borrows the same hand-painted patina.
    pts=[v.co for v in mesh.vertices]
    lo=V(map(min,zip(*pts)));hi=V(map(max,zip(*pts)))
    scale=.978/max(hi-lo)
    centre=(hi+lo)*.5
    uv=mesh.uv_layers.new(name='Patina')
    for poly in mesh.polygons:
        n=poly.normal
        axis=max(range(3),key=lambda i:abs(n[i]))
        u,v=((1,2),(0,2),(0,1))[axis]
        for i in poly.loop_indices:
            point=(mesh.vertices[mesh.loops[i].vertex_index].co-centre)*scale
            uv.data[i].uv=(.5+point[u],.5+point[v])
    obj.parent=rig
    mod=obj.modifiers.new('Anatomy','ARMATURE')
    mod.object=rig
    return obj


def create(code):
    model=Anatomy(code)
    if code=='regent':return model.regent()
    if code.startswith('foe'):return model.statue()
    import CreatureFen
    return CreatureFen.create(model)


def main():
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    local='--study' in args
    subset=bool(args)
    codes=[k for k in args if not k.startswith('--')] if subset else ['foe'+str(i) for i in range(25)]+['regent']+[
        'breed'+str(i) for i in range(1,9)]+['ironmask','rook','moth','toad','crow','wisp']
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    scene=bpy.context.scene
    scene.render.fps=24
    scene.frame_start=1;scene.frame_end=48
    scene.view_settings.view_transform='Standard'
    report={}
    groups=[]
    for index,code in enumerate(codes):
        model=create(code)
        group=bpy.data.collections.new(code)
        scene.collection.children.link(group)
        groups.append(group)
        rig=armature(model,group)
        obj=skin(model,rig,group)
        bpy.context.view_layer.update()
        actions=animate(model,rig)
        scene.frame_set(1)
        if not local:MotionExport.export(code,rig,[obj],actions)
        else:MotionExport.paint(obj.data.materials)
        rig.animation_data.action=actions['idle']
        rig.location=(index//5*4,index%5*4,0)
        report[code]=dict(bones=list(model.bones),actions=list(actions),triangles=len(model.tris),
                          vertices=len(obj.data.vertices),gait=model.gait,
                          feet=[l[2] for l in sorted(model.legs,key=lambda l: (l[2].startswith('hand'),l[3]))],
                          stride_walk=round(stride(model,False),6),stride_run=round(stride(model,True),6))
        group.hide_viewport=True
        print('CREATURE',code,len(model.bones),'bones',len(model.tris),'faces',flush=True)
    for group in groups:group.hide_viewport=False
    scene.frame_set(1)
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            view=area.spaces.active
            view.shading.color_type='MATERIAL'
            view.overlay.show_overlays=False
            view.region_3d.view_distance=22
            view.region_3d.view_location=(10,8,1)
            view.region_3d.view_rotation=V((-9,4,-6)).to_track_quat('-Z','Y')
    path=OUT/'CreatureStudy.blend' if subset else ART/'CreatureRigs.blend'
    (OUT/('study.json' if subset else 'rigs.json')).write_text(json.dumps(report,indent=2)+'\n')
    if not subset:(ART/'CreatureCatalog.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    bpy.ops.wm.save_as_mainfile(filepath=str(path),compress=True,relative_remap=False)


if __name__=='__main__':main()
