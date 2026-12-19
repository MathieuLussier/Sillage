"""Épreuve des neuf héros. Compare les pivots historiques aux clips animés
dans un repère à trois axes. Voir ART_DIRECTION.md pour la portée des tests.
blender -b Art/HeroRigs.blend --python-exit-code 1 -P Art/Poses.py
blender -b Art/Sillage.blend --python-exit-code 1 -P Art/Poses.py
"""
import bpy
from mathutils import Vector as V, Matrix
from mathutils.bvhtree import BVHTree
from math import pi,radians,sin,cos

def check(i,foot,stride,swing,dodge):
    h,w=(.82,1.12) if i==1 else (1,1)
    cut,wind=sin((1-swing)*pi),sin(swing*2*pi)
    bend=-23 if dodge else -(4*stride+3*cut)
    weapon=(8*cut+bend,-12*wind,3*cut) if i in (2,3) else (bend-21*cut+10*wind-7*foot,-60*wind-15*cut,24*cut)
    def lift(t):
        a=radians(33*t)
        return abs(sin(a))*(.165533 if t>0 else .256733)-.84*h*(1-cos(a))+.045*h*max(0,t)
    pieces=[
        ('body',(0,0,.84*h),(bend,-8*foot-14*cut,2*foot),.037*abs(foot)),
        ('left',(0,-.18*w,.84*h),(33*foot,0,0),lift(foot)),
        ('right',(0,.18*w,.84*h),(-33*foot,0,0),lift(-foot)),
        ('sword',(0,.36*w,1.38*h),weapon,0),
        ('guard',(0,-.36*w,1.38*h),(7*foot-8*cut+bend,12*cut,0),0)]
    contacts=[]
    depths=[]
    for part,o,(pitch,yaw,roll),bob in pieces:
        data=bpy.data.objects[part+str(i)].data
        rot=Matrix.Rotation(radians(yaw),3,'Z')@Matrix.Rotation(-radians(pitch),3,'Y')@Matrix.Rotation(-radians(roll),3,'X')
        pivot=V(o)
        verts=[pivot+rot@(v.co-pivot)+V((0,0,bob)) for v in data.vertices]
        depths.append(min(v.z for v in verts))
        tree=BVHTree.FromPolygons(verts,[tuple(f.vertices) for f in data.polygons],all_triangles=True)
        if part=='body':body=tree
        else:contacts.append(len(tree.overlap(body)))
    return contacts,depths

def legacy():
    # The pre-rig test copied a shared swing from the original five heroes.
    # Keep its numerical witness, including the defect found by extending it
    # to the Reaper. It never described the entire runtime strike or dash.
    poses=[(0,0,0,False),(1,1,0,False),(-1,1,0,False),(.5,1,.25,False),
           (0,0,.5,False),(-.5,1,.75,False),(0,0,0,True),(1,1,.5,True),(-1,1,.5,True)]
    known=[]
    for i in range(9):
        result=[check(i,*pose) for pose in poses]
        print(i,'minimum contacts',*[min(row[0][j] for row in result) for j in range(4)])
        print(i,'minimum Z',*[round(min(row[1][j] for row in result),3) for j in range(5)])
        for (contacts,depths),pose in zip(result,poses):
            assert min(contacts)>0,(i,pose,'disconnected',contacts)
            assert abs(min(depths[1],depths[2]))<.0001,(i,pose,'no planted foot',depths)
            if i==7 and pose==(1,1,.5,True) and abs(depths[3]+.087543)<.00001:
                assert min(depths[:3]+depths[4:])>-.0001
                known.append((i,pose,depths[3]))
            else:
                assert min(depths)>-.0001,(i,pose,'below ground',depths)
    print('STATIC WITNESS',len(poses)*9,'poses, recorded penetrations',known)

def articulated():
    from pathlib import Path
    import sys
    import json
    root=Path(__file__).resolve().parent
    sys.path.insert(0,str(root))
    from HeroActions import check_poses, LENGTHS
    output=root.parent/'Local'/'A16'/'HeroAudit'
    output.mkdir(parents=True,exist_ok=True)
    summary={}
    for i in range(9):
        name='hero'+str(i)
        rig=bpy.data.objects[name]
        assert rig.type=='ARMATURE' and 0<len(rig.data.bones)<=64
        objects=[bpy.data.objects[part+str(i)] for part in ('body','left','right','sword','guard')]
        actions={key:bpy.data.actions[f'{name}.{key}'] for key in LENGTHS}
        for obj in objects:
            assert obj.parent==rig and obj.find_armature()==rig
            mesh=obj.data
            uv=mesh.uv_layers.active.data
            for v in mesh.vertices:
                assert 0<len(v.groups)<=4 and abs(sum(g.weight for g in v.groups)-1)<.0001
            for f in mesh.polygons:
                a,b,c=[uv[k].uv for k in f.loop_indices]
                assert abs((a-b).cross(c-b))>1.e-7
        check_poses(i,rig,objects,actions,output)
        # Detect intersections on evaluated geometry. Build only the relevant
        # triangles for each test, not generic bounding capsules. Headwear
        # includes the dwarf's beard. Mantle vs boots omits the fixed collar.
        def region(ob,names):
            vids={v.index for v in ob.data.vertices
                  if any(ob.vertex_groups[g.group].name.startswith(names) and g.weight>.5 for g in v.groups)}
            return [tuple(f.vertices) for f in ob.data.polygons if all(v in vids for v in f.vertices)]
        body,left,right,sword,guard=objects
        torso=[tuple(f.vertices) for f in body.data.polygons]
        cloak=region(body,('cape1','cape2'))
        tools=[region(o,('weapon',)) for o in (sword,guard)]
        upper=[region(o,('upper_arm.'+s,'clavicle.'+s)) for o,s in ((sword,'R'),(guard,'L'))]
        boots=[region(o,('foot','shin')) for o in (left,right)]
        legs=[[tuple(f.vertices) for f in o.data.polygons] for o in (left,right)]
        assert torso and cloak and all(upper) and all(tools) and all(boots)
        overlaps=[]
        count=0
        for key,action in actions.items():
            rig.animation_data.action=action
            for frame in range(1,LENGTHS[key]+2):
                bpy.context.scene.frame_set(frame)
                deps=bpy.context.evaluated_depsgraph_get()
                verts={o:[v.co.copy() for v in o.evaluated_get(deps).data.vertices] for o in objects}
                def tree(obj,polys):
                    return BVHTree.FromPolygons(verts[obj],polys,all_triangles=True)
                obstacles=[tree(body,torso),tree(left,legs[0]),tree(right,legs[1])]
                hem=tree(body,cloak)
                weapons=[tree(sword,tools[0]),tree(guard,tools[1])]
                if i==5 and weapons[0].overlap(weapons[1]):
                    overlaps.append((key,frame,'axes'))
                if i in (1,6) and key in ('death','rise') and weapons[0].overlap(tree(sword,upper[0])):
                    overlaps.append((key,frame,'upper_arm.R'))
                if i in (5,6) and key=='attack':
                    # Follow both shafts through the hand-off, including the
                    # opposite pauldron when the arms cross in projection.
                    for part,faces,arm in zip((sword,guard),upper,'RL'):
                        shoulder=tree(part,faces)
                        for weapon,side in zip(weapons,'RL'):
                            if weapon.overlap(shoulder):
                                overlaps.append((key,frame,f'weapon.{side} vs upper_arm.{arm}'))
                for side in range(2):
                    if any(ob.overlap(weapons[side]) for ob in obstacles):
                        overlaps.append((key,frame,('weapon.R','weapon.L')[side]))
                    if hem.overlap(tree((left,right)[side],boots[side])):
                        overlaps.append((key,frame,('shin.L','shin.R')[side]))
                count+=1
        summary[name]={'samples':count,'intersections':overlaps}
        print(name,'surface samples',count,'intersections',overlaps,flush=True)
        rig.animation_data.action=actions['idle']
    (output/'surface-tests.json').write_text(json.dumps(summary,indent=2))
    assert not any(item['intersections'] for item in summary.values()),'See surface-tests.json'
    print('OK articulated poses',sum(item['samples'] for item in summary.values()))

if 'hero0' in bpy.data.objects:
    articulated()
else:
    legacy()
