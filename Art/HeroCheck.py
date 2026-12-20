"""Historical parity check for a matched alpha.19 scene and export.
The nine active scenes are verified independently by Art/HeroAudit.py.
Use Tools/Motion.ps1 -HeroesOnly -VerifyOnly from the project root."""
import bpy
import json
import math
import sys
from mathutils import Matrix,Quaternion,Vector
from mathutils.bvhtree import BVHTree
from pathlib import Path
from struct import Struct

ART=Path(__file__).resolve().parent
sys.path.insert(0,str(ART))
from MotionExport import pigment

GAME=ART.parent/'Content'/'Motions'
FILE=ART.parent/'Local'/'A16'/'HeroAudit'/'readback.json'
BONE=Struct('<48si6f')
CLIP=Struct('<24sIf')
SAMPLE=Struct('<10f')
CONTACT=Struct('<i6f')
VERTEX=Struct('<5f4B4f')

def close(a,b):
    return len(a)==len(b) and all(abs(x-y)<.000002 for x,y in zip(a,b))

def fleet_pigments():
    parts={}
    for line in (ART/'Fleet.txt').read_text(encoding='ascii').splitlines():
        if line.startswith('mesh '):
            rows=parts[line.split()[1]]=[]
        else:
            r,g,b,glow=map(int,line.split()[-4:])
            rows.append((bytes((r,g,b)),glow))
    return parts

FLEET=fleet_pigments()

def geometry(idx,names,faces):
    name=f'hero{idx}'
    buffer=(ART/'Rigs'/(name+'.tri')).read_bytes()
    assert buffer[:12]==Struct('<4sII').pack(b'SKM1',len(names),faces)
    offset=12
    changed={}
    cloth=set()
    for part in ('body','left','right','sword','guard'):
        obj=bpy.data.objects[part+str(idx)]
        mesh=obj.data
        uv=mesh.uv_layers.active.data
        for tri,(rgb,glow) in zip(mesh.loop_triangles,FLEET[obj.name],strict=True):
            mat=mesh.materials[tri.material_index]
            token=mat.name.split()[1]
            r,g,b,emission=pigment(mat)
            assert buffer[offset:offset+8]==Struct('<4Bf').pack(r,g,b,255,emission),(name,mat.name,'export')
            # MotionExport reads the hex key, not the viewport colour. Check
            # the saved material separately and protect every original halo.
            exported=buffer[offset:offset+3]
            linear=[((c/255+.055)/1.055)**2.4 if c>10 else c/3294.6 for c in exported]
            assert close(linear,mat.diffuse_color[:3]),(name,mat.name,'viewport')
            assert bytes.fromhex(token[:6])==exported and token.count('+')==glow==emission
            assert not glow or rgb==exported
            joint=names[buffer[offset+28]]
            if joint=='cape1' and not glow:cloth.add(exported)
            if rgb!=exported:
                assert part not in ('left','right')
                changed[joint]=changed.get(joint,0)+1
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
    for joint in ('cape1','clavicle.R','clavicle.L','weapon.R','weapon.L'):
        assert changed.get(joint,0)>=10,(name,joint,'missing finish')
    assert len(cloth)>=4,(name,'flat cape')
    print('PIGMENT',name,sum(changed.values()),changed,flush=True)
    return frozenset(cloth)

def check_staff():
    """Check the complete staff including the ferrule below the hand."""
    rig=bpy.data.objects['hero8']
    sword=bpy.data.objects['sword8']
    guard=bpy.data.objects['guard8']
    def region(obj,*groups):
        indices={obj.vertex_groups[g].index for g in groups}
        vertices={v.index for v in obj.data.vertices if any(g.group in indices for g in v.groups)}
        faces=[tuple(f.vertices) for f in obj.data.polygons if not groups or vertices.intersection(f.vertices)]
        assert faces,(obj.name,groups)
        return obj,faces
    staff=region(sword,'weapon.R')
    skull=region(guard,'weapon.L')
    pauldron=region(guard,'clavicle.L')
    legs=[region(bpy.data.objects[p+'8']) for p in ('right','left')]
    obstacles=[region(bpy.data.objects['body8']),*legs]
    obstacles.append(region(sword,'upper_arm.R','clavicle.R'))
    hits={obj.name:[] for obj,_ in obstacles+[pauldron]}
    strides=[]
    releases=[]
    for clip in bpy.data.actions:
        if not clip.name.startswith('hero8.'):continue
        rig.animation_data.action=clip
        for frame in range(1,int(clip.frame_range[1])+1):
            bpy.context.scene.frame_set(frame)
            deps=bpy.context.evaluated_depsgraph_get()
            # In motion the attack owns the pelvis and the stride keeps the
            # legs. Compare both in pelvis space before runtime foot locks.
            pelvis=rig.pose.bones['pelvis'].matrix.inverted()
            def tree(part):
                obj,faces=part
                mesh=obj.evaluated_get(deps).data
                return BVHTree.FromPolygons([pelvis @ v.co for v in mesh.vertices],faces,all_triangles=True)
            shaft=tree(staff)
            if clip.name in ('hero8.walk','hero8.run') and frame<clip.frame_range[1]:
                strides.append((clip.name,frame,[tree(leg) for leg in legs]))
            if clip.name=='hero8.attack' and 8<=frame<=12:releases.append((frame,shaft))
            for part in obstacles:
                if shaft.overlap(tree(part)):hits[part[0].name].append((clip.name,frame))
            if tree(skull).overlap(tree(pauldron)):hits[guard.name].append((clip.name,frame))
    assert len(strides)==52 and len(releases)==5
    hits['stride']=[(attack,gait,frame) for attack,shaft in releases for gait,frame,feet in strides
                    if any(shaft.overlap(leg) for leg in feet)]
    # Sample/Game, 1280x720, looking down 55 degrees, actor facing +Y.
    # At release, move the grip at least six pixels from its old projected
    # position. Preserve a more compact stance at rest than in the study.
    def screen_y(point):
        _,y,z=point
        forward=-y-.65
        up=z-.52
        c,s=math.cos(math.radians(55)),math.sin(math.radians(55))
        return -(forward*s+up*c)*(720*32/19)/(32+forward*c-up*s)
    rig.animation_data.action=bpy.data.actions['hero8.attack']
    bpy.context.scene.frame_set(9)
    # World-space reference at release (alpha.18.1); quaternion signs may flip.
    for name,reference in [('hand.R',(.677889,-.094460,.089189,-.723594)),
                           ('weapon.R',(.702109,.658239,-.080866,-.259276))]:
        rotation=(rig.matrix_world @ rig.pose.bones[name].matrix).to_quaternion()
        assert abs(rotation.dot(Quaternion(reference).normalized()))>.999999,(name,rotation)
    release=rig.pose.bones['weapon.R'].head.copy()
    # Compare both sides of the transition, including the moving elbow, to
    # alpha.18.1. Checking the socket alone misses an uncompensated wrist.
    for clip in ('death','rise'):
        rig.animation_data.action=bpy.data.actions['hero8.'+clip]
        for frame,hand,staff in (
            (11,(.863233,-.096607,.057566,-.492121),(.736898,.666231,.109755,-.032723)),
            (16,(.873713,-.191222,.105514,-.434657),(.758934,.612593,.212675,-.059322)),
            (31,(.872657,-.279367,.142843,-.374192),(.773190,.550723,.304169,-.079770))):
            bpy.context.scene.frame_set(frame if clip=='death' else 32-frame)
            for name,reference in [('hand.R',hand),('weapon.R',staff)]:
                rotation=(rig.matrix_world @ rig.pose.bones[name].matrix).to_quaternion()
                assert abs(rotation.dot(Quaternion(reference).normalized()))>.999999,(clip,frame,name,rotation)
    shift=screen_y(release)-screen_y((.632199,.160410,1.016371))
    rig.animation_data.action=bpy.data.actions['hero8.idle']
    bpy.context.scene.frame_set(1)
    idle=rig.pose.bones['weapon.R'].head
    print('H8 staff and skull intersections', {k:len(v) for k,v in hits.items()},
          'release offset px',shift,'release grip',tuple(release),'rest grip Y',idle.y,flush=True)
    assert not any(hits.values()),{k:v[:3] for k,v in hits.items() if v}
    assert shift>=6 and .63<idle.y<.78,('H8 grip',shift,idle.y)
    # Reserve lateral clearance for a planted boot when strafing; keep a
    # forward reach beyond the resting grip at the moment of release.
    assert release.y>=.70 and release.x>idle.x+.12,('H8 strafe',release)

def check_strikes():
    """Measure the weapon surfaces actually posed, in metres, +X forward.
    R/L are wrists, r/l are the blade tip, top of the weapon or the shield.
    The three samples are wind-up, release and follow-through at 30 Hz.
    """
    errors=[]
    for i in range(8):
        rig=bpy.data.objects[f'hero{i}']
        rig.animation_data.action=bpy.data.actions[f'hero{i}.attack']
        tips={}
        for side,part in [('R','sword'),('L','guard')]:
            obj=bpy.data.objects[f'{part}{i}']
            group=obj.vertex_groups['weapon.'+side].index
            vertices=[v for v in obj.data.vertices if any(g.group==group and g.weight>.999 for g in v.groups)]
            axis=0 if side=='R' and i in (0,7) else 2
            tips[side]=(obj,max(vertices,key=lambda v:v.co[axis]).index)
        poses=[]
        if i==2:
            # The white string is a straight rod with circular end caps.
            bow=tips['L'][0]
            string={j for f in bow.data.polygons
                    if bow.data.materials[f.material_index].name=='Pigment fff3de'
                    for j in f.vertices}
            assert len(string)==12
        for frame in (6,9,12):
            bpy.context.scene.frame_set(frame)
            deps=bpy.context.evaluated_depsgraph_get()
            bones=rig.evaluated_get(deps).pose.bones
            sample={}
            for side,(obj,tip) in tips.items():
                grip=bones['hand.'+side].head.copy()
                point=obj.evaluated_get(deps).data.vertices[tip].co.copy()
                assert (grip-bones['weapon.'+side].head).length<.00001
                reach=(obj.data.vertices[tip].co-rig.data.bones['hand.'+side].head_local).length
                assert abs((point-grip).length-reach)<.00001,(i,side,frame,'grip')
                sample[side]=grip
                sample[side.lower()]=point
            if i==2:
                vertices=bow.evaluated_get(deps).data.vertices
                centre=sum((vertices[j].co for j in string),Vector())/len(string)
                sample['draw']=(centre-sample['R']).length
            if i==7 and frame==6:
                # MotionLab::MotionCamera, profile at 720p, hero facing +Y.
                # The spine of the crescent can leave the frame before its tip.
                mesh=tips['R'][0].evaluated_get(deps).data
                pitch=math.radians(6)
                focal=640/math.tan(math.radians(77/2))
                def top(p):
                    depth,height=4.5-p.y,p.z-1.55
                    c,s=math.cos(pitch),math.sin(pitch)
                    return 360-focal*(height*c+depth*s)/(depth*c-height*s)
                margin=min(top(v.co) for v in mesh.vertices)
                assert margin>12,('scythe profile',frame,margin)
                print('H7 profile wind-up margin',margin,flush=True)
            poses.append(sample)
        a,b,c=poses
        if i==0: # cut through the forward line, shield up on the back beat
            ok=a['l'].z>1.56 and b['r'].x>1.85 and abs(b['r'].y)<.7 and c['r'].y<b['r'].y-.55
        elif i==1: # high axe falling across the leading shoulder
            ok=a['r'].z>1.87 and b['r'].x>1.25 and c['r'].z<.82 and c['r'].y<-.32
        elif i==2: # bow already raised before release, arrow along +X, hand recoils
            ok=(a['L'].x>a['R'].x+.25 and b['L'].x>.65 and b['r'].x>b['R'].x+.55
                and abs(b['r'].y-b['R'].y)<.20 and c['R'].x<b['R'].x-.14 and c['L'].x>.6
                and a['draw']>.32 and b['draw']<.09 and c['draw']>.21)
        elif i==3: # crystal thrust, offhand orb held clear of its pauldron
            ok=b['r'].x>1.60 and b['r'].z>1.7 and b['l'].y<-.67 and c['r'].z>b['r'].z+.13
        elif i==4: # hammer drops vertically behind the shield line
            ok=a['r'].z>2.53 and b['r'].x>1.8 and b['r'].z<1.25 and abs(c['r'].y-b['r'].y)<.24
        elif i==5: # alternate axes without closing the gap between the blades
            ok=b['r'].x>b['l'].x+.44 and c['l'].x>c['r'].x+.25 and min(p['r'].y-p['l'].y for p in poses)>.46
        elif i==6: # trident points over the disc, tips clear the head
            ok=b['r'].x>1.32 and abs(b['r'].y)<.60 and b['l'].y<-.38 and b['R'].x>a['R'].x+.19
        else: # scythe passes through an open arc in front of the body
            ok=a['r'].y>1.5 and b['r'].x>1.66 and b['r'].z>.9 and c['r'].y<b['r'].y-.72
        if not ok:errors.append(i)
        print('STRIKE',i,ok,[[tuple(round(x,3) for x in p[k]) for k in 'RrLl'] for p in poses],flush=True)
        rig.animation_data.action=bpy.data.actions[f'hero{i}.idle']
    assert not errors,('Missing strike signatures',errors)

def check_attack_between_keys(idx,source,clips,bones,names):
    """Check exported local deltas at 60 Hz. Blender interpolates differently."""
    def surface(obj,*groups):
        weights=[[(names.index(obj.vertex_groups[g.group].name),g.weight) for g in v.groups]
                 for v in obj.data.vertices]
        selected={names.index(g) for g in groups}
        faces=[tuple(f.vertices) for f in obj.data.polygons
               if not groups or all(any(k in selected and w==1. for k,w in weights[v]) for v in f.vertices)]
        assert faces
        def posed(matrices):
            points=[sum(((matrices[k]@v.co)*w for k,w in weights[v.index]),Vector())
                    for v in obj.data.vertices]
            return BVHTree.FromPolygons(points,faces,all_triangles=True)
        return posed
    size=len(names)*SAMPLE.size
    def mix(a,b,t):
        p,q,s=a
        v,r,z=b
        if q.dot(r)<0:r=-r
        return p.lerp(v,t),(q*(1-t)+r*t).normalized(),s.lerp(z,t)
    def sample(clip,t):
        offset,frames=clips[clip]
        at=t*(frames-1)
        j=min(int(at),frames-2)
        def transform(pos):
            x,y,z,a,b,c,d,sx,sy,sz=SAMPLE.unpack_from(source,pos)
            return Vector((x,y,z)),Quaternion((d,a,b,c)),Vector((sx,sy,sz))
        row=[]
        for k in range(len(names)):
            pos=offset+j*size+k*SAMPLE.size
            lo,hi=transform(pos),transform(pos+size)
            assert lo[1].dot(hi[1])>=0
            row.append(mix(lo,hi,at-j))
        return row
    def compose(row):
        matrices=[]
        for k,bone in enumerate(bones):
            m=Matrix.LocRotScale(*row[k])
            parent=bone[1]
            matrices.append(matrices[parent]@m if parent>=0 else m)
        return matrices
    spans=clips['attack'][1]-1
    if idx in (5,6):
        arms=[]
        for part,side in (('sword','R'),('guard','L')):
            obj=bpy.data.objects[part+str(idx)]
            arms.append((side,surface(obj,'weapon.'+side),surface(obj,'upper_arm.'+side,'clavicle.'+side)))
        def clear(matrices,phase):
            for side,tool,arm in arms:
                assert not tool(matrices).overlap(arm(matrices)),('handle vs arm',idx,side,phase)
        for j in range(spans):
            clear(compose(sample('attack',(j+.5)/spans)),('half',j+1))
        # The shaft can still catch the running arm halfway through wind-up.
        for steps in range(1,8):
            w=1-steps/(60*.13)
            aim=sample('attack',w*.37)
            for phase in (0,.25,.5,.75):
                base=sample('run',phase)
                clear(compose([mix(a,b,w) for a,b in zip(base,aim)]),('run',phase,steps))
        return
    torso=surface(bpy.data.objects['body2'])
    weapon=surface(bpy.data.objects['guard2'],'weapon.L')
    arrow=surface(bpy.data.objects['sword2'],'weapon.R')
    for j in range(spans):
        matrices=compose(sample('attack',(j+.5)/spans))
        assert not weapon(matrices).overlap(torso(matrices)),('bow vs body at 60 Hz',2*j+1)
    # WindStage and MotionSkin blend the last 130 ms of reload into the
    # current gait. Isolated keys can clear the hood and still clip in game.
    for steps in (2,1):
        w=1-steps/(60*.13)
        aim=sample('attack',w*.37)
        for clip in ('idle','walk','run'):
            base=sample(clip,.25)
            matrices=compose([mix(a,b,w) for a,b in zip(base,aim)])
            body=torso(matrices)
            for item in (weapon,arrow):
                assert not item(matrices).overlap(body),('draw vs body',clip,steps)

def validate(idx):
    name=f'hero{idx}'
    rig=bpy.data.objects[name]
    scene=bpy.context.scene
    source=(GAME/(name+'.pose')).read_bytes()
    magic,n,clips,faces,z=Struct('<4sIIIf').unpack_from(source)
    assert (magic,n,clips)==(b'SKA1',23,11) and abs(z)<.00001
    assert scene.render.fps/scene.render.fps_base==30
    bones=[BONE.unpack_from(source,20+j*BONE.size) for j in range(n)]
    names=[row[0].rstrip(b'\0').decode('ascii') for row in bones]
    assert names==[b.name for b in rig.data.bones]
    inverse=[b.matrix_local.inverted() for b in rig.data.bones]
    for j,b in enumerate(rig.data.bones):
        assert bones[j][1]==(names.index(b.parent.name) if b.parent else -1)
        assert close(bones[j][2:5],b.head_local) and close(bones[j][5:8],b.tail_local)
    cloth=geometry(idx,names,faces)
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
    samples={}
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
        samples[key]=(offset,frames)
        if key in ('attack','cast','skill'):
            assert start+.4*(end-start)==action.pose_markers['contact'].frame=={'attack':9,'cast':13,'skill':11}[key]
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
    if idx in (2,5,6):check_attack_between_keys(idx,source,samples,bones,names)
    assert worst<.00003 and drift<.00003 and vertical<.00003,(name,worst,drift,vertical)
    rig.animation_data.action=bpy.data.actions[name+'.idle']
    return dict(triangles=faces,clips=clips,export_samples=sum(keys.values()),
                max_matrix_coefficient_error=worst,stance_drift_mm=drift*1000,
                stance_vertical_mm=vertical*1000),cloth

records={}
palettes={}
for i in range(9):
    records[f'hero{i}'],cloth=validate(i)
    assert cloth not in palettes,('same cape palette',palettes.get(cloth),i)
    palettes[cloth]=i
check_staff()
check_strikes()
FILE.parent.mkdir(exist_ok=True,parents=True)
FILE.write_text(json.dumps(records,indent=2)+'\n')
print('HERO EXPORT',sum(v['export_samples'] for v in records.values()),'samples')
for name in ('max_matrix_coefficient_error','stance_drift_mm','stance_vertical_mm'):
    print(name,max(v[name] for v in records.values()))
