"""Review the actual Blender actions at 24 fps. Only writes under Local."""
import bpy,sys,json,subprocess,shutil
from pathlib import Path
from mathutils import Vector as V
art=Path(__file__).resolve().parent
out=art.parent/'Local'/'A16'/'FauneAudit'
if Path(bpy.data.filepath).name!='CreatureRigs.blend':
    raise RuntimeError('Open Art/CreatureRigs.blend as the background input first')
scene=bpy.context.scene
cam=bpy.data.cameras.new('Profil')
cam.type='ORTHO'
camera=bpy.data.objects.new('Étude',cam)
scene.collection.objects.link(camera)
scene.camera=camera
camera.location=(5,-18,3)
camera.rotation_euler=(-camera.location).to_track_quat('-Z','Y').to_euler()
rot=camera.rotation_euler.to_quaternion()
scene.render.engine='BLENDER_WORKBENCH'
scene.render.resolution_percentage=100
scene.display.shading.light='STUDIO'
scene.display.shading.color_type='MATERIAL'
scene.display.shading.show_shadows=False
scene.display.shading.show_cavity=True
scene.display.render_aa='FXAA'
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.015,.023,.041)
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.compression=10
book=json.loads((art/'CreatureCatalog.json').read_text())
tiles='--checker' in sys.argv
if tiles:
    grid=bpy.data.images.new('QA grid',256,256)
    grid.generated_type='UV_GRID'
    for mat in bpy.data.materials:
        if not mat.node_tree:continue
        tex=mat.node_tree.nodes.new('ShaderNodeTexImage')
        tex.image=grid
        mat.node_tree.nodes.active=tex
    scene.display.shading.color_type='TEXTURE'
    scene.display.shading.light='FLAT'
else:
    # Wing beats run uninterrupted through the cut to the attack study.
    for key,entry in book.items():
        if 'attack' in entry['actions'] or key=='toad':continue
        action=bpy.data.actions[key+'.idle'].copy()
        action.name=key+'.continuation'
        for bag in action.layers[0].strips[0].channelbags:
            for curve in bag.fcurves:
                for pt in curve.keyframe_points:
                    pt.co.x-=24
                    pt.handle_left.x-=24
                    pt.handle_right.x-=24
                curve.update()
def render(name,ids,w,h,px,py,reference=False):
    folder=out/name
    folder.mkdir(exist_ok=True)
    scene.render.resolution_x=px;scene.render.resolution_y=py
    cam.ortho_scale=w*4
    dy=w*4*py/px/h
    for g in scene.collection.children:g.hide_render=g.name not in ids
    refs=[]
    for i,key in enumerate(ids):
        rig=bpy.data.objects[key]
        mesh=rig.children[0]
        v=[v.co for v in mesh.data.vertices]
        size=min(2.78/max(p.z for p in v),1.465/max(abs(p.x)+.124*abs(p.y) for p in v))
        if key in ('rook','moth','toad','crow','breed3','wisp'):size=1.7 if key in ('crow','rook') else 4.9
        rig.scale=(size,)*3
        x=((i*(2 if reference else 1))%w-(w-1)/2)*4.
        y=((h-1)/2-i//(w//2 if reference else w))*dy
        y-=size*(max(p.z for p in v)+min(p.z for p in v))*.5
        rig.location=rot@V((x+(4. if reference else 0.),y,0))
        if reference:
            obj=bpy.data.objects.new(key+'-Source',mesh.data)
            refs.append(obj)
            scene.collection.objects.link(obj)
            obj.location=rot@V((x,y,0))
            obj.scale=(size,)*3
    for j in ([5,32] if tiles else range(48)):
        for key in ids:
            rig=bpy.data.objects[key]
            if j<24:action='walk'
            elif key=='toad':action='dodge'
            else:action='attack'
            if action not in book[key]['actions']:action='idle'
            if not tiles and j>=24 and action=='idle':action='continuation'
            act=bpy.data.actions[key+'.'+action]
            rig.animation_data.action=act
            # At this global frame each clip is evaluated from its own start.
        if j<24:scene.frame_set(j+1)
        else:scene.frame_set(j-23)
        scene.render.filepath=str(folder/('%03d.png'%j))
        bpy.ops.render.render(write_still=True)
    for obj in refs:bpy.data.objects.remove(obj,do_unlink=True)
    if not tiles and shutil.which('ffmpeg'):
        subprocess.run(['ffmpeg','-v','error','-y','-threads','2','-framerate','24',
                        '-i',str(folder/'%03d.png'),'-an','-vcodec','libx264',
                        '-pix_fmt','yuv420p','-crf','15','-preset','veryfast',
                        '-threads','2','-movflags','+faststart',str(out/(name+'.mp4'))],check=True)


if tiles:
    render('Checker',list(book),8,5,2048,1264)
else:
    render('Prototypes',['foe0','foe4','regent','foe2'],4,2,1120,512,True)
    render('Bestiaire',list(book),8,5,1536,944)
