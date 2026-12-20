"""Prises de profil des actions source, pour la galerie de contrôle privée.

Aucune écriture dans les scènes d’auteur. Ouvrir une scène à la fois.
Les durées sont celles du fichier Blender. Les transitions du jeu ne sont
pas reproduites ici. La copie ram du corps peut porter un damier UV.
"""
import argparse
from pathlib import Path
import json
import math
import subprocess
import sys

import bpy
from mathutils import Vector
import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from HeroExport import ROOT, open_source, sha256, bevel_and_uv
from HeroSources import frames
from HeroPortrait import STUDIO
from HeroAudit import locations

LABELS = dict(idle='Repos', walk='Marche', run='Course', attack='Attaque',
              cast='Pouvoir', skill='Technique', guard='Garde', dodge='Esquive',
              hit='Impact reçu', death='Chute', rise='Relevage')
LABELS['cast.carnage']='Carnage'


def pose(rig, act):
    rig.animation_data.action=act
    rig.animation_data.action_slot=act.slots[0]


def profile(scene, index, rig, objects, actions):
    # Afficher l’orientation de jeu, comme en armurerie. Garder une caméra
    # fixe sur l’intégralité des actions pour juger les appuis.
    rig.scale.y=-1
    eye=Vector((.35,-.94,.09)).normalized()
    rot=(-eye).to_track_quat('-Z','Y')
    matrix=np.asarray(rot.inverted().to_matrix())[:2]
    lo=np.full(2,math.inf)
    hi=np.full(2,-math.inf)
    for key,act in actions.items():
        pose(rig,act)
        for n in range(1,frames(index)[key]+2):
            scene.frame_set(n)
            graph=bpy.context.evaluated_depsgraph_get()
            for ob in objects:
                obj=ob.evaluated_get(graph)
                t=matrix @ np.asarray(obj.matrix_world)[:3]
                coords=locations(obj.data) @ t[:,:3].T+t[:,3]
                lo=np.minimum(lo,coords.min(axis=0))
                hi=np.maximum(hi,coords.max(axis=0))
    cam=bpy.data.cameras.new('Profil')
    cam.type='ORTHO'
    cam.ortho_scale=max(hi-lo)*1.095
    centre=(lo+hi)/2
    item=bpy.data.objects.new('Profil',cam)
    scene.collection.objects.link(item)
    item.rotation_euler=rot.to_euler()
    item.location=rot @ Vector((centre[0],centre[1],10))
    scene.camera=item
    print('PROFILE',index,lo,hi,cam.ortho_scale,flush=True)


def checker(objects):
    mat=bpy.data.materials.new('Damier')
    tree=mat.node_tree
    check=tree.nodes.new('ShaderNodeTexChecker')
    check.inputs['Scale'].default_value=12
    check.inputs['Color1'].default_value=(.9,.88,.74,1)
    check.inputs['Color2'].default_value=(.028,.22,.36,1)
    coord=tree.nodes.new('ShaderNodeTexCoord')
    tree.links.new(coord.outputs['UV'],check.inputs['Vector'])
    bsdf=next(n for n in tree.nodes if n.type=='BSDF_PRINCIPLED')
    tree.links.new(check.outputs['Color'],bsdf.inputs['Base Color'])
    for ob in objects:
        for slot in ob.material_slots:
            slot.material=mat


def studio(scene, rig, objects, args):
    for ob in scene.objects:
        ob.hide_render=ob!=rig and ob not in objects
    scene.world=bpy.data.worlds.new('Lecture')
    bg=scene.world.node_tree.nodes.get('Background')
    bg.inputs[0].default_value=(.25,.33,.5,1)
    # A darker backdrop keeps the weapon tips readable. The world still
    # lights the model using the palette of the corresponding portrait.
    env=scene.world.node_tree
    mix=env.nodes.new('ShaderNodeMixRGB')
    mix.inputs[1].default_value=(.25,.33,.5,1)
    mix.inputs[2].default_value=(.015,.025,.052,1)
    ray=env.nodes.new('ShaderNodeLightPath')
    env.links.new(ray.outputs['Is Camera Ray'],mix.inputs[0])
    env.links.new(mix.outputs[0],bg.inputs[0])
    for name,energy,color,k in STUDIO:
        lamp=bpy.data.lights.new(name,'SUN')
        lamp.energy=energy
        lamp.color=color
        lamp.angle=.07
        light=bpy.data.objects.new(name,lamp)
        scene.collection.objects.link(light)
        light.rotation_euler=(-Vector((k[0],-k[1],k[2]))).to_track_quat('-Z','Y').to_euler()
    scene.view_settings.view_transform='Standard'
    scene.view_settings.look='None'
    scene.view_settings.exposure=0
    scene.view_settings.gamma=1
    r=scene.render
    r.engine='CYCLES'
    r.use_persistent_data=True
    scene.cycles.device='CPU'
    scene.cycles.samples=args.samples
    scene.cycles.max_bounces=1
    scene.cycles.seed=26
    scene.cycles.use_denoising=True
    r.film_transparent=False
    r.use_compositing=r.use_sequencer=r.use_border=False
    r.resolution_x=r.resolution_y=args.size
    r.pixel_aspect_x=r.pixel_aspect_y=1
    r.resolution_percentage=100
    r.image_settings.file_format='PNG'
    r.image_settings.color_mode='RGB'
    r.image_settings.color_depth='8'
    r.image_settings.compression=20
    r.use_file_extension=True
    r.use_overwrite=False
    scene.frame_step=1


def encode(folder, paths, fps):
    movie=folder/'Profil.mp4'
    process=subprocess.Popen(['ffmpeg','-nostdin','-n','-loglevel','error','-f','image2pipe',
                            '-framerate',str(fps),'-vcodec','png','-i','-','-c:v','libx264',
                            '-preset','fast','-crf','14','-pix_fmt','yuv420p','-threads','3',
                            '-movflags','+faststart',movie],stdin=subprocess.PIPE)
    with process:
        for path in paths:
            process.stdin.write(path.read_bytes())
        process.stdin.close()
    assert process.returncode==0
    stream=json.loads(subprocess.check_output(['ffprobe','-v','error','-of','json','-show_streams',movie]))['streams'][0]
    assert int(stream['nb_frames'])==len(paths) and stream['r_frame_rate']==f'{fps}/1'
    return sha256(movie)


def review(i,args):
    source,sig,rig,groups,actions=open_source(i)
    origin=json.loads((ROOT/f'Art/Heroes/hero{i}.json').read_text(encoding='utf8'))
    assert origin['sha256']==sig
    scene=bpy.context.scene
    folder=args.folder.resolve()/f'hero{i}'
    folder.mkdir(parents=True,exist_ok=False)
    objects=[ob for group in groups for ob in group]
    if i==8:
        for ob in objects:
            bevel_and_uv(ob)
    studio(scene,rig,objects,args)
    profile(scene,i,rig,objects,actions)
    spans=frames(i)
    record=[]
    paths=[]
    # Re-évaluer réellement la scène aux demi-images des contacts.
    # Les numéros de fichiers du film commencent à 2 à 60 Hz.
    rate = args.fps//30
    scene.render.frame_map_old=100
    scene.render.frame_map_new=100*rate
    for key in (['attack'] if args.study else LABELS):
        if key not in actions:
            continue
        pose(rig,actions[key])
        first=rate
        length=spans[key]*rate
        scene.frame_start=first
        scene.frame_end=first+length-1
        scene.frame_set(first+1)
        assert abs(scene.frame_current_final-(1+1/rate))<.0001, scene.frame_current_final
        scene.frame_set(first)
        scene.render.filepath=str(folder/(key+'-####'))
        assert bpy.ops.render.render(animation=True)=={'FINISHED'}
        record.append(dict(name=key,label=LABELS[key],start=len(paths),span=length))
        paths.extend(folder/f'{key}-{n:04}.png' for n in range(first,first+length))
    movie=encode(folder,paths,args.fps)
    scene.render.frame_map_new=100
    scene.frame_start=1
    checker(objects)
    scene.frame_end=spans['idle']
    for key,n in (('idle',1),('run',8),('attack',9)):
        pose(rig,actions[key])
        scene.frame_set(n)
        scene.render.filepath=str(folder/f'UV-{key}.png')
        assert bpy.ops.render.render(write_still=True)=={'FINISHED'}
    assert sha256(source)==sig
    report=dict(source=sig,clip=movie,frames=len(paths),fps=args.fps,actions=record)
    (folder/'Prise.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf8')
    print('PREVIEW',i,len(paths),len(record),flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('folder',type=Path)
    p.add_argument('--heroes',type=int,nargs='+',choices=range(9),default=list(range(9)))
    p.add_argument('--fps',type=int,default=30,choices=(30,60))
    p.add_argument('--size',type=int,default=448)
    p.add_argument('--samples',type=int,default=4)
    p.add_argument('--study',action='store_true')
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    if not args.folder.resolve().is_relative_to((ROOT/'Local').resolve()):
        raise ValueError("Garder les prises d’atelier sous Local")
    for i in args.heroes:
        review(i,args)
