"""Blender 5.1 · staging sous Local uniquement, jamais de sauvegarde Blender.

    blender -b --factory-startup --disable-autoexec --python-exit-code 1 \
        -P Art/HeroExport.py -- Local/Heroes/Essai --heroes 0 4 8
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import sys
from collections import Counter

import bpy
from mathutils import Vector
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import MotionExport
import MotionContacts
from HeroSources import ART, SCENES, PARTS, ARCHIVE, STUDIO, CONTACTS, AXES, groups, frames, stride, sample_count

ROOT = ART.parent

def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def open_source(i):
    source = ART/SCENES[i]
    signature = sha256(source)
    bpy.ops.wm.open_mainfile(filepath=str(source), load_ui=False, use_scripts=False)
    data, scene = bpy.data, bpy.context.scene
    code = f'hero{i}'
    rig = data.objects[code]
    assert not data.libraries and len(data.armatures) == 1 and rig.type == 'ARMATURE'
    assert scene.render.fps / scene.render.fps_base == 30 and 1 <= len(rig.data.bones) <= 64
    assert tuple(rig.scale) == (1,1,1) and tuple(rig.location) == tuple(rig.rotation_euler) == (0,0,0)
    if rig.parent:
        assert i==2 and rig.parent.type=='EMPTY' and rig.matrix_world.determinant()<0
        # Studio-only mirror. HeroPortrait establishes its own camera convention.
        rig.parent=None
        bpy.context.view_layer.update()
    assert rig.matrix_world.is_identity
    assert not rig.animation_data.drivers and not rig.animation_data.use_tweak_mode
    rig.animation_data.use_nla = False
    rig.hide_set(False)
    for name in ('head','chest','hand.L','hand.R','weapon.L','weapon.R','foot.L','foot.R'):
        assert name in rig.data.bones, (code, name)
    pieces = [[data.objects[k] for k in names] for names in groups(i)]
    actors = [ob for group in pieces for ob in group]
    assert set(actors) == {o for o in rig.children if o.type == 'MESH'}
    assert {o.name for o in data.objects if o.type == 'MESH' and o not in actors} == STUDIO.get(i,set())
    for ob in actors:
        assert ob.parent == rig and ob.find_armature() == rig and not ob.hide_render
        assert not ob.data.shape_keys and not ob.animation_data, (code, ob.name)
        assert [m.type for m in ob.modifiers] == (['BEVEL','ARMATURE'] if i==8 else ['ARMATURE'])
        assert all(m.show_render and m.show_viewport for m in ob.modifiers)
        assert all(g.name in rig.data.bones for g in ob.vertex_groups if any(
            v.group==g.index and v.weight>0 for p in ob.data.vertices for v in p.groups))
    actions = {k: data.actions[code+'.'+k] for k in frames(i)}
    assert {a.name for a in data.actions} == {a.name for a in actions.values()} | ARCHIVE.get(i,set())
    for k,act in actions.items():
        assert len(act.slots)==1 and tuple(act.frame_range)==(1,frames(i)[k]+1), (code,k,act.frame_range)
    hits = AXES if i == 5 else CONTACTS
    for k,times in hits.items():
        act=actions[k]
        if i==5 and k!='skill':
            assert tuple(act['impacts']) == times
        else:
            assert [m.frame for m in act.pose_markers if m.name in ('contact','Hâte')] == list(times)
    return source, signature, rig, pieces, actions

def bevel_and_uv(ob):
    # Les biseaux existent en amont du déformeur. Appliquer seulement le
    # premier modificateur dans la copie RAM, jamais sur une pose évaluée.
    ob.hide_set(False)
    bpy.context.view_layer.objects.active=ob
    assert bpy.ops.object.modifier_apply(modifier=ob.modifiers[0].name)=={'FINISHED'}
    assert [m.type for m in ob.modifiers]==['ARMATURE']
    mesh=ob.data
    assert not mesh.uv_layers
    uv=mesh.uv_layers.new(name='Patine')
    # Projection dans le plan le moins déformé de chaque facette. Échelle
    # commune pour garder la taille du grain sur les doigts et la hampe.
    lo,hi=map(Vector,zip(*[(min(p.co[j] for p in mesh.vertices),
                           max(p.co[j] for p in mesh.vertices)) for j in range(3)]))
    centre=(lo+hi)*.5
    scale=.92/max(.42, max(hi-lo))
    for f in mesh.polygons:
        axis=max(range(3),key=lambda j:abs(f.normal[j]))
        u,v=((1,2),(0,2),(0,1))[axis]
        for k in f.loop_indices:
            p=(mesh.vertices[mesh.loops[k].vertex_index].co-centre)*scale
            uv.data[k].uv=(.5+p[u],.5+p[v])
    # Les pigments de l'Ossuaire portent des noms, sans suffixe de halo.
    for mat in mesh.materials:
        shader=next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        mat['glow']=float(shader.inputs['Emission Strength'].default_value)

def part_info(ob):
    mesh=ob.data
    mesh.calc_loop_triangles()
    weights=[sum(w.weight for w in v.groups) for v in mesh.vertices]
    assert weights and max(abs(1-w) for w in weights)<.0001, (ob.name,min(weights),max(weights))
    assert mesh.uv_layers.active and all(t.area>=0 and math.isfinite(t.area) for t in mesh.loop_triangles)
    assert all(all(math.isfinite(x) for x in v.co) for v in mesh.vertices)
    return dict(name=ob.name, vertices=len(mesh.vertices), triangles=len(mesh.loop_triangles),
                degenerate=sum(t.area<1.6e-8 for t in mesh.loop_triangles),
                influences=dict(Counter(sum(w.weight>1e-6 for w in v.groups) for v in mesh.vertices)),
                groups=sorted({ob.vertex_groups[w.group].name for v in mesh.vertices for w in v.groups if w.weight>1e-6}),
                uv=mesh.uv_layers.active.name, mean_weight_error=sum(abs(w-1) for w in weights)/len(weights),
                pigments={m.name:MotionExport.pigment(m) for m in mesh.materials})

def fallback(i, pieces):
    # Une pièce d'Insignes comprend les emblèmes de casque et de bottes.
    # Classer ces derniers par leurs poids. Aucun découpage par plage de faces.
    table=bytearray()
    for part,objects in enumerate(pieces):
        for o in objects:
            m=o.data
            if i==2 and o.name=='sword2':
                # Dans le rendu rigide, laisser la réserve dans le carquois.
                for t in m.loop_triangles:
                    names={o.vertex_groups[g.group].name for k in t.vertices for g in m.vertices[k].groups if g.weight}
                    table.append(0 if names=={'weapon.R'} else part)
            elif i==4 and o.name=='Insignes':
                for t in m.loop_triangles:
                    names={o.vertex_groups[g.group].name for k in t.vertices for g in m.vertices[k].groups if g.weight}
                    assert len(names)==1
                    table.append({'head':0,'foot.L':1,'foot.R':2}[names.pop()])
            else:
                table.extend(bytes([part])*len(m.loop_triangles))
    assert set(table)==set(range(len(PARTS)))
    return table

def export_one(i,target,portraits):
    source, signature, rig, pieces, actions = open_source(i)
    code=rig.name
    objects=[o for group in pieces for o in group]
    report=dict(source=SCENES[i], sha256=signature, bones=[b.name for b in rig.data.bones],
                contacts=AXES if i==5 else CONTACTS, excluded=sorted(STUDIO.get(i,set())),
                archives=sorted(ARCHIVE.get(i,set())), fps=30)
    if portraits:
        import HeroPortrait
        report['portrait']=HeroPortrait.render(i,rig,objects,actions['idle'],target,portraits)
        if i==0 and portraits=='Final':
            report['banner']=HeroPortrait.render(i,rig,objects,actions['idle'],target,'Veille')
    if i==8:
        for ob in objects:
            bevel_and_uv(ob)
        bpy.context.view_layer.update()
    report['parts']=[part_info(o) for o in objects]
    # Garder chaque image source, y compris les demi-images de Carnage.
    samples={k:sample_count(i,k) for k in frames(i)}
    MotionExport.export(code,rig,objects,actions,project=target,samples=samples)
    contacts=stride(i)
    if i==2:
        arrow,bow=bpy.data.objects['sword2'],bpy.data.objects['guard2']
        report['archery']=contacts['archery']=[list(arrow['encoche']),list(arrow['pointe']),list(bow['corde'])]
    MotionContacts.markers(code,contacts,project=target)
    geo=target/'Art'/'Rigs'
    motion=target/'Content'/'Motions'
    parts=fallback(i,pieces)
    (geo/(code+'.parts')).write_bytes(parts)
    report['legacy']={name:parts.count(j) for j,name in enumerate(PARTS)}
    report['samples']=samples
    report['outputs']={p.relative_to(target).as_posix():sha256(p) for p in
                       [geo/(code+'.tri'),geo/(code+'.parts'),motion/(code+'.pose'),motion/(code+'.sole')]}
    if portraits:
        path=target/'Content'/'Atelier'/(code+'.png')
        report['outputs'][path.relative_to(target).as_posix()]=sha256(path)
        if 'banner' in report:
            import os,subprocess
            env={**os.environ,'NODE_PATH':str(ROOT/'Local/SteamArt/node_modules')}
            subprocess.run(['node',str(ROOT/'Tools/SteamArt.cjs'),'--stage',str(target)],
                           env=env,cwd=ROOT,check=True)
            for rel in ('Art/Heroes/Veille.png','Content/Atelier/Banniere.png','Content/Atelier/Citadelle.png'):
                report['outputs'][rel]=sha256(target/rel)
    assert signature==sha256(source)
    (target/(code+'.json')).write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf8')
    print('VALID',i,SCENES[i],len(rig.data.bones),len(parts),len(actions),flush=True)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('stage',type=Path)
    p.add_argument('--heroes',type=int,nargs='+',choices=range(9),default=list(range(9)))
    p.add_argument('--portraits',choices=['A','B','C','Final'])
    a=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    target=a.stage.resolve()
    if (ROOT/'Local').resolve() not in target.parents:raise SystemExit("Le dossier d'essai doit rester sous Local")
    target.mkdir(parents=True,exist_ok=False)
    for i in a.heroes:
        export_one(i,target,a.portraits)

if __name__=='__main__':main()
