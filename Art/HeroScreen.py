"""Profiles from evaluated armatures and material renders.
blender -b Art/HeroRigs.blend -t 2 --python-exit-code 1 -P Art/HeroScreen.py -- 8 0
Append --film for 30 Hz video frames, --paint for Cycles, --checker for UV review.
"""
from pathlib import Path
from mathutils import Vector as V
import sys
import bpy


out=Path(__file__).resolve().parents[1]/'Local'/'A16'/'HeroAudit'
args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
ids=[int(s) for s in args if s.isdigit()] or [8,0]
out=out/('profiles-'+'-'.join(map(str,ids)))
out.mkdir(parents=True,exist_ok=True)
scene=bpy.context.scene
all_rigs=[bpy.data.objects['hero'+str(i)] for i in ids]
for ob in scene.objects:
    ob.hide_render=ob.type=='MESH' and ob.parent not in all_rigs
for n,rig in enumerate(all_rigs):
    rig.location=((n-(len(all_rigs)-1)*.5)*3.64,0,0)
cam=bpy.data.cameras.new('Profile')
cam.type='ORTHO'
cam.ortho_scale=3.64*len(ids)
eye=bpy.data.objects.new('Study',cam)
scene.collection.objects.link(eye)
scene.camera=eye
eye.location=(-.09,-10,2.02)
eye.rotation_euler=(V((.09,0,1.27))-eye.location).to_track_quat('-Z','Y').to_euler()
scene.world=bpy.data.worlds.new('Study')
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.04,.076,.156,1)
scene.world.color=(.023,.044,.081)
scene.view_settings.view_transform='Standard'
scene.render.engine='BLENDER_WORKBENCH'
scene.display.shading.light='STUDIO'
scene.display.shading.color_type='MATERIAL'
scene.display.shading.show_specular_highlight=False
scene.display.shading.show_shadows=False
scene.display.shading.show_cavity=True
scene.display.shading.cavity_type='WORLD'
scene.display.shading.background_type='WORLD'
scene.display.render_aa='5'
scene.render.resolution_x=480*len(ids)
scene.render.resolution_y=400
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG'
if '--paint' in args or '--checker' in args:
    scene.render.engine='CYCLES'
    scene.cycles.samples=16
    scene.cycles.max_bounces=1
    scene.cycles.use_denoising=True
    if '--checker' in args:
        checker=bpy.data.images.new('UV check',width=512,height=512)
        checker.generated_type='UV_GRID'
        for mat in bpy.data.materials:
            if not mat.node_tree:continue
            shader=mat.node_tree.nodes.get('Principled BSDF')
            if not shader:continue
            tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
            tex.image=checker
            mat.node_tree.links.new(tex.outputs[0],shader.inputs['Base Color'])
    for name,energy,color,rot in [('Key',2.42,(1,.91,.8),(.55,.62,.2)),('Fill',1.75,(1,.74,.52),(-.29,-1.84,.46)),('Rim',.85,(.72,.9,1),(-.914,.46,.33))]:
        light=bpy.data.lights.new(name,'SUN')
        light.energy=energy
        light.color=color
        light.angle=.09
        obj=bpy.data.objects.new(name,light)
        scene.collection.objects.link(obj)
        obj.rotation_euler=rot
        obj.location=(7,-8,11)
bpy.ops.mesh.primitive_plane_add(size=100,location=(0,0,-.001))
floor=bpy.context.object
stone=bpy.data.materials.new('floor')
stone.diffuse_color=(.09,.12,.16,1)
stone.node_tree.nodes.get('Principled BSDF').inputs[0].default_value=stone.diffuse_color
stone.node_tree.nodes.get('Principled BSDF').inputs['Roughness'].default_value=1.
floor.data.materials.append(stone)
if '--back' in args:
    eye.location=(-9,-.7,3.3)
    eye.rotation_euler=(V((0,0,1.27))-eye.location).to_track_quat('-Z','Y').to_euler()
    for n,rig in enumerate(all_rigs):rig.location=(0,-(n-(len(all_rigs)-1)*.5)*3.64,0)
    out=out/'back'
    out.mkdir(exist_ok=True)
if '--grid' in args:
    assert len(ids)==9 and '--back' not in args
    cam.ortho_scale=3.72*3
    scene.render.resolution_x=1440
    scene.render.resolution_y=1260
    eye.location=(0,-10,1.19)
    eye.rotation_euler=(V((0,0,1.19))-eye.location).to_track_quat('-Z','Y').to_euler()
    floor.hide_render=True
    height=3.72*420/480
    for n,rig in enumerate(all_rigs):
        rig.location=((n%3-1)*3.72-.135,0,(1-n//3)*height)
    for row in (-1,0,1):
        bpy.ops.mesh.primitive_cube_add(size=1,location=(0,.05,row*height-.031))
        slab=bpy.context.object
        slab.dimensions=(11.16,3,.062)
        slab.data.materials.append(stone)
elif '--back' not in args and '--paint' not in args and '--checker' not in args:
    floor.hide_render=True
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,.05,-.031))
    slab=bpy.context.object
    slab.dimensions=(len(ids)*3.64,1.86,.062)
    slab.data.materials.append(stone)
counter=0
for action,poses in [('idle',[1]),('walk',[1,8,13]),('run',[5]),('attack',[6,9,12]),('cast',[13]),('skill',[11]),('dodge',[6]),('hit',[3]),('guard',[6]),('death',[30]),('rise',[15])]:
    for i,rig in zip(ids,all_rigs):
        rig.animation_data.action=bpy.data.actions[f'hero{i}.{action}']
    if '--film' in args:
        if action not in ('walk','run','attack','cast','dodge','death','rise'):continue
        poses=list(range(1,int(rig.animation_data.action.frame_range[1])))
        if action in ('walk','run'):poses*=2
    if '--checker' in args or '--paint' in args:
        if action!='idle':continue
    for frame in poses:
        scene.frame_set(frame)
        label='checker' if '--checker' in args else 'paint' if '--paint' in args else f'{action}-{frame:02}'
        if '--film' in args:label=f'f-{counter:04}'
        scene.render.filepath=str(out/(label+'.png'))
        bpy.ops.render.render(write_still=True)
        counter+=1
