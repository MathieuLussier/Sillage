"""Relecture indépendante des corps, de toutes les poses et des appuis.

Lancer dans un nouveau processus Blender. Les scènes sont ouvertes en
lecture seule. La géométrie de référence est celle calculée par Blender
avec ses modificateurs.
"""
import argparse
import json
import math
from pathlib import Path
import struct
import sys

import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HeroExport import open_source, sha256, ROOT
from HeroSources import stride, frames, AXES, CONTACTS, sample_count
from MotionExport import pigment

vertex=np.dtype([('p','<f4',3),('uv','<f4',2),('joints','u1',4),('weights','<f4',4)])
facet=np.dtype([('color','u1',4),('glow','<f4'),('corner',vertex,3)])
assert facet.itemsize==128

def locations(mesh):
    result=np.empty(len(mesh.vertices)*3,dtype=np.float32)
    mesh.vertices.foreach_get('co',result)
    return result.reshape((-1,3))

def read_mesh(i,rig,objects,tri,parts,names):
    scene=bpy.context.scene
    rig.data.pose_position='REST'
    scene.frame_set(1)
    graph=bpy.context.evaluated_depsgraph_get()
    face=0
    meshes=[]
    for part,group in enumerate(objects):
        for ob in group:
            ev=ob.evaluated_get(graph)
            mesh=ev.data
            mesh.calc_loop_triangles()
            aux=mesh.uv_layers.active
            transform=rig.matrix_world.inverted()@ev.matrix_world
            assert transform.is_identity, (i,ob.name,transform)
            coords=locations(mesh)
            groups=[]
            all_joints=np.zeros((len(coords),4),dtype=int)
            all_weights=np.zeros((len(coords),4))
            for v in mesh.vertices:
                g={names.index(ob.vertex_groups[w.group].name):w.weight for w in v.groups if w.weight>1.e-6}
                assert 1<=len(g)<=4 and abs(sum(g.values())-1)<.0001
                groups.append(g)
                all_joints[v.index,:len(g)]=list(g.keys())
                all_weights[v.index,:len(g)]=list(g.values())
            meshes.append((ob,coords,all_joints,all_weights))
            for f in mesh.loop_triangles:
                src=tri[face]
                m=mesh.materials[f.material_index]
                r,g,b,glow=pigment(m)
                if i==8:
                    shader=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
                    glow=shader.inputs['Emission Strength'].default_value
                assert tuple(src['color'])==(r,g,b,255) and abs(src['glow']-glow)<.00001
                if ob.name=='sword2':
                    arrow=all(set(groups[j])=={names.index('weapon.R')} for j in f.vertices)
                    assert parts[face]==(0 if arrow else part)
                elif ob.name!='Insignes':assert parts[face]==part
                for k,idx in enumerate(f.vertices):
                    c=src['corner'][k]
                    assert np.abs(c['p']-coords[idx]).max()<1.e-6,(ob.name,face,k)
                    actual={int(j):float(w) for j,w in zip(c['joints'],c['weights']) if w}
                    assert actual.keys()==groups[idx].keys()
                    assert max(abs(w-groups[idx][j]) for j,w in actual.items())<.00001
                    if aux:
                        u,v=aux.data[f.loops[k]].uv
                        assert abs(c['uv'][0]-u)<1.e-6 and abs(c['uv'][1]+v-1)<1.e-6
                    else:
                        assert i==8 and min(c['uv'])>=0 and max(c['uv'])<=1
                face+=1
    assert face==len(tri)
    rig.data.pose_position='POSE'
    scene.frame_set(1)
    return meshes

def skin(meshes,chain,graph):
    # Relire les points de Blender déformés plutôt que réutiliser les matrices
    # de l'exporteur. Le shader somme les mêmes quatre contributions linéaires.
    worst=0
    floor=10
    for ob,coords,joints,w in meshes:
        active=w.max(axis=0)>0
        matrices=chain[joints[:,active]]
        result=np.einsum('ij,ijkl->ikl',w[:,active],matrices)
        deformed=np.einsum('ijk,ik->ij',result[:,:3,:3],coords)+result[:,:3,3]
        truth=locations(ob.evaluated_get(graph).data)
        worst=max(worst,float(np.max(np.abs(deformed-truth))))
        floor=min(floor,float(np.min(deformed[:,2])))
    return worst,floor

def audit(i,project):
    source,sig,rig,objects,acts=open_source(i)
    code=rig.name
    stage=project/'Content'/'Motions'
    geo=project/'Art'/'Rigs'
    data=(stage/(code+'.pose')).read_bytes()
    soles=(stage/(code+'.sole')).read_bytes()
    raw=(geo/(code+'.tri')).read_bytes()
    parts=(geo/(code+'.parts')).read_bytes()
    magic,n,count,faces,bottom=struct.unpack_from('<4sIIIf',data)
    assert magic==b'SKA1' and n==len(rig.data.bones) and count==len(acts)
    assert raw[:12]==struct.pack('<4sII',b'SKM1',n,faces)
    assert len(raw)==12+128*faces and len(parts)==faces and set(parts)==set(range(5))
    tri=np.frombuffer(raw,dtype=facet,offset=12)
    assert abs(np.min(tri['corner']['p'][:,:,2])-bottom)<1e-6
    assert np.isfinite(tri['corner']['uv']).all()
    bones=list(rig.data.bones)
    names=[b.name for b in bones]
    if i==8:
        for side in ('.L','.R'):
            for child,parent in [('foot','shin'),('shin','thigh'),('weapon','hand')]:
                assert rig.data.bones[child+side].parent.name==parent+side
    parents=[names.index(b.parent.name) if b.parent else -1 for b in bones]
    rest=[b.matrix_local.inverted() for b in bones]
    for j,b in enumerate(bones):
        name,parent,*xyz=struct.unpack_from('<48si6f',data,20+76*j)
        assert name.rstrip(b'\0').decode()==b.name and parent==parents[j] and parent<j
        assert (Vector(xyz[:3])-b.head_local).length<.00001 and (Vector(xyz[3:])-b.tail_local).length<.00001
    meshes=read_mesh(i,rig,objects,tri,parts,names)
    walk,run,feet=struct.unpack_from('<ffI',soles)
    assert feet==2 and len(soles)==(108 if i==2 else 68)
    if i==2:
        magic,*marks=struct.unpack_from('<4s9f',soles,68)
        arrow=bpy.data.objects['sword2']
        ref=[*arrow['encoche'],*arrow['pointe'],*bpy.data.objects['guard2']['corde']]
        assert magic==b'BOW1' and max(abs(a-b) for a,b in zip(marks,ref))<1e-6
    assert abs(walk-stride(i)['stride_walk'])+abs(run-stride(i)['stride_run'])<.00001
    pins=[struct.unpack_from('<i6f',soles,12+28*j) for j in range(2)]
    assert [names[pin[0]] for pin in pins]==['foot.L','foot.R']
    offset=20+76*n
    report={}
    scene=bpy.context.scene
    for _ in range(count):
        label,samples,duration=struct.unpack_from('<24sIf',data,offset)
        offset+=32
        key=label.rstrip(b'\0').decode()
        span=frames(i)[key]
        assert samples==sample_count(i,key)
        assert key not in report and abs(duration-span/30)<.00001
        rig.animation_data.action=acts[key]
        rig.animation_data.action_slot=acts[key].slots[0]
        hits=(AXES if i==5 else CONTACTS).get(key,())
        drift=vertical=matrix_err=skin_err=cycle=grip=0.
        floor=10.
        planted={}
        signals=[]
        for j in range(samples):
            phase=j/(samples-1)
            frame=1+phase*span
            scene.frame_set(math.floor(frame),subframe=frame-math.floor(frame))
            graph=bpy.context.evaluated_depsgraph_get()
            ev=rig.evaluated_get(graph).pose.bones
            chain=[]
            for b,name in enumerate(names):
                x,y,z,qx,qy,qz,qw,sx,sy,sz=struct.unpack_from('<10f',data,offset)
                offset+=40
                local=Matrix.LocRotScale(Vector((x,y,z)), Quaternion((qw,qx,qy,qz)), Vector((sx,sy,sz)))
                chain.append(chain[parents[b]]@local if parents[b]>=0 else local)
                expected=ev[name].matrix@rest[b]
                matrix_err=max(matrix_err,max(abs(e) for row in chain[-1]-expected for e in row))
            if j==0:start=chain
            if j==samples-1 and key in ('idle','walk','run') or i==5 and key in AXES and j==samples-1:
                cycle=max(abs(v) for x,y in zip(start,chain) for row in x-y for v in row)
            if i==2 and key=='attack' and 7.<=frame<=9.:
                # weapon.R follows the arrow, weapon.L the bowstring. Their
                # distance from the wrist is deliberately variable.
                nock=chain[names.index('weapon.R')]@Vector(bpy.data.objects['sword2']['encoche'])
                cord=chain[names.index('weapon.L')]@Vector(bpy.data.objects['guard2']['corde'])
                grip=max(grip,(nock-cord).length)
            for side in (() if i==2 else ('.L','.R')):
                a=ev['hand'+side].head
                b=ev['weapon'+side].head
                gap=(bones[names.index('hand'+side)].head_local-bones[names.index('weapon'+side)].head_local).length
                grip=max(grip,abs((b-a).length-gap))
            if key in ('walk','run'):
                length=walk if key=='walk' else run
                for foot,p in enumerate(pins):
                    # Comme Support dans MotionSkin, la course H8 inclut une suspension.
                    stance=.40 if i==8 and key=='run' else .50
                    if not foot*.5<=phase<=foot*.5+stance:continue
                    for marker in (1,4):
                        tip=chain[p[0]]@Vector(p[marker:marker+3])
                        tip.x+=length*phase
                        drift=max(drift,(tip-planted.setdefault((foot,marker),tip)).length)
                        vertical=max(vertical,abs(tip.z))
            if any(abs(frame-t)<1.e-6 for t in hits):
                signals.append(dict(frame=frame,L=list(ev['weapon.L'].head),R=list(ev['weapon.R'].head)))
            error,low=skin(meshes,np.array(chain,dtype=np.float64),graph)
            skin_err=max(skin_err,error)
            floor=min(floor,low)
        report[key]=dict(samples=samples,duration=duration,contacts=signals,matrix_error=matrix_err,
                         skin_mm=1000*skin_err,drift_mm=1000*drift,vertical_mm=1000*vertical,
                         floor_mm=1000*floor,loop=cycle,grip_mm=1000*grip)
        assert len(signals)==len(hits)
        assert max(drift,vertical)<.00004 and floor>-.0001, (code,key,drift,vertical,floor)
        assert grip<(.002 if i==2 else .00005), (code,key,grip)
        assert max(matrix_err,skin_err,cycle)<.00005, (code,key,matrix_err,skin_err,cycle)
    assert offset==len(data) and sha256(source)==sig
    summary={name:max(v[name] for v in report.values()) for name in
             ('matrix_error','skin_mm','drift_mm','vertical_mm','loop','grip_mm')}
    summary.update(floor_mm=min(v['floor_mm'] for v in report.values()),
                   samples=sum(v['samples'] for v in report.values()),bones=n,
                   faces=faces,sha256=sig,actions=report)
    print('AUDIT',i,summary['samples'],' '.join(f'{k}={v:.7f}' for k,v in summary.items() if isinstance(v,float)),flush=True)
    return summary

def main():
    p=argparse.ArgumentParser()
    p.add_argument('project',type=Path)
    p.add_argument('reports',type=Path)
    p.add_argument('--heroes',type=int,nargs='+',choices=range(9),default=list(range(9)))
    a=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    if (ROOT/'Local').resolve() not in a.reports.resolve().parents:raise SystemExit('Preuves sous Local uniquement')
    a.reports.mkdir(exist_ok=True,parents=True)
    for i in a.heroes:
        result=audit(i,a.project.resolve())
        (a.reports/f'hero{i}.json').write_text(json.dumps(result,indent=2),encoding='utf8')

if __name__=='__main__':main()
