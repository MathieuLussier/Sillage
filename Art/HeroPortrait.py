"""Rendu hors ligne depuis l'action idle du même modèle que la partie.

La direction de la clé et du contre-jour reste identique entre les neuf vues.
Les cadrages A, B et C peuvent être relus sans changer le projet.
"""
from math import cos,sin,radians
from mathutils import Vector
import bpy
from pathlib import Path
import struct


ANGLES={'A':(8,5.5),'B':(-23,3.5),'C':(23,10),
        'D':(-27,5),'E':(-2,5),'Veille':(-162,-3),'Sommet':(-121,4),'Ronde':(-178,-6)}
STUDIO=[('Clé',2.7,(1,.91,.82),(6,-4,7)),('Renvoi',1.25,(.69,.8,1),(4,5,2)),
        ('Contour',4.2,(.47,.9,1),(-4,1,4))]
DUSK=[('Couchant',5.6,(1,.68,.34),(7,1,3)),('Lune',.68,(.56,.68,1),(-4,-6,5)),
      ('Bord',2.6,(1,.76,.43),(2,7,2))]
CHOICES='BBAADDECA'

def remove_stamps(path):
    # Cycles stamps the absolute path and wall clock into every PNG.
    # Keep the exact IDAT data, color space and alpha. Rebuilding the same
    # image must not republish a workstation path or touch the atlas.
    raw=path.read_bytes()
    start=8
    out=bytearray(raw[:8])
    while start<len(raw):
        n,key=struct.unpack_from('>I4s',raw,start)
        end=start+n+12
        if end>len(raw):raise ValueError(path)
        if key not in (b'tEXt',b'iTXt',b'zTXt',b'eXIf',b'tIME'):
            out+=raw[start:end]
        start=end
    path.write_bytes(out)

def render(i,rig,actors,idle,target,take):
    # Unreal is left-handed. Invert the staging axis once, at render
    # time, so a staff or shield stays on the same side as in the armory.
    scale=rig.scale.copy()
    try:
        rig.scale.y=-1
        return compose(i,rig,actors,idle,target,take)
    finally:
        rig.scale=scale
        bpy.context.view_layer.update()

def compose(i,rig,actors,idle,target,take):
    banner=take in ('Veille','Sommet','Ronde')
    scene=bpy.context.scene
    for ob in scene.objects:
        ob.hide_render=ob!=rig and ob not in actors
    rig.animation_data.action=idle
    rig.animation_data.action_slot=idle.slots[0]
    scene.frame_set(1)
    scene.world=bpy.data.worlds.new('Atelier')
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.075,.104,.21,1) if banner else (.25,.33,.5,1)
    scene.view_settings.view_transform='Standard'
    scene.view_settings.look='None'
    scene.view_settings.exposure=0
    scene.view_settings.gamma=1
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=12
    scene.cycles.seed=13
    scene.cycles.max_bounces=1
    scene.cycles.use_denoising=True
    scene.render.film_transparent=True
    scene.render.use_compositing=False
    scene.render.use_sequencer=False
    scene.render.use_border=False
    scene.render.resolution_x=scene.render.resolution_y=1152 if banner else 780
    scene.render.pixel_aspect_x=scene.render.pixel_aspect_y=1
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.render.image_settings.color_depth='8'
    for name,energy,color,key in DUSK if banner else STUDIO:
        lamp=bpy.data.lights.new(name,'SUN')
        lamp.energy=energy
        lamp.color=color
        lamp.angle=.09
        light=bpy.data.objects.new(name,lamp)
        scene.collection.objects.link(light)
        light.rotation_euler=(-Vector((key[0],-key[1],key[2]))).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.cameras.new('Portrait')
    cam.type='ORTHO'
    eye=bpy.data.objects.new('Portrait',cam)
    scene.collection.objects.link(eye)
    scene.camera=eye
    graph=bpy.context.evaluated_depsgraph_get()
    pts=[]
    for ob in actors:
        ev=ob.evaluated_get(graph)
        pts.extend(ev.matrix_world @ v.co for v in ev.data.vertices)
    head=rig.matrix_world @ rig.pose.bones['head'].head
    view=CHOICES[i] if take=='Final' else take
    yaw,pitch=map(radians,ANGLES[view])
    unit=Vector((cos(yaw)*cos(pitch),-sin(yaw)*cos(pitch),sin(pitch)))
    q=(-unit).to_track_quat('-Z','Y')
    eye.rotation_euler=q.to_euler()
    local=[q.inverted() @ v for v in pts]
    x0,x1=min(v.x for v in local),max(v.x for v in local)
    y0,y1=min(v.y for v in local),max(v.y for v in local)
    # Le nom dans le salon et l'ellipse du carrousel partagent la ligne des pieds.
    # On ne rogne ni hache, ni pointe. L'axe du visage prime sur le centre de l'arme.
    cam.ortho_scale=scale=max((x1-x0)/.91,(y1-y0)/.702)
    face=q.inverted() @ head
    x=max(x1-.455*scale,min(face.x,x0+.455*scale))
    y=y0+.39*scale
    eye.location=q @ Vector((x,y,10))
    out=target/'Content'/'Atelier'
    out.mkdir(parents=True,exist_ok=True)
    sky=target/'Art'/'Heroes'
    if banner:sky.mkdir(parents=True,exist_ok=True)
    scene.render.filepath=str(sky/(view+'.png') if banner else out/f'hero{i}.png')
    bpy.ops.render.render(write_still=True)
    remove_stamps(Path(scene.render.filepath))
    return dict(view=view,scale=scale,head=[.5+(face.x-x)/scale,.5-(face.y-y)/scale],
                bounds=[.5+(x0-x)/scale,.5-(y1-y)/scale,.5+(x1-x)/scale,.5-(y0-y)/scale])
