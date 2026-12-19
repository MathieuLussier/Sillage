"""Blender actions. Pelvis in world metres, other rotations in the bind
parent frame. X forward, Z up. Every contact is an editable key at 40%."""
from math import cos, sin, sqrt, pi, tau, radians
from mathutils import Vector as V, Euler, Quaternion
import bpy

# Frames between endpoints at 24 fps, including both ends for the game.
TIMES = dict(idle=48, walk=24, run=16, attack=20, cast=25, skill=30,
             guard=20, dodge=15, hit=10, death=25, rise=25)
IDENTITY=Quaternion()
ZERO=V((0,0,0))


def smooth(t):
    x=max(0.,min(1.,t))
    return x*x*(3-2*x)


def pulse(t, start, peak, end):
    return smooth((t-start)/(peak-start)) if t<peak else smooth((end-t)/(end-peak))


def angle(x=0,y=0,z=0):
    return Euler(tuple(map(radians,(x,y,z))), 'XYZ').to_quaternion()


def solve(hip,knee,ankle,base,target,pole):
    """Two links with a fixed pole. A reachable target never stretches bone."""
    a=(hip-knee).length
    b=(knee-ankle).length
    u=(target-base).normalized()
    v=(pole-u*pole.dot(u)).normalized()
    if v.length_squared<.1:v=u.orthogonal().normalized()
    dist=max(abs(a-b)+.0001,min(a+b-.0001,(target-base).length))
    along=(a*a-b*b+dist*dist)/(2*dist)
    elbow=base+u*along+v*sqrt(max(0,a*a-along*along))
    q1=(knee-hip).rotation_difference(elbow-base)
    q2=(ankle-knee).rotation_difference((base+u*dist)-elbow)
    return q1,q2


def stride(anatomy, run):
    if not anatomy.legs:return 0.
    def reach(leg):
        h,k,a=(anatomy.bones[n][1] for n in leg[:3])
        return (h-k).length+(k-a).length
    # The hydra crawls on two splayed forelimbs closer to full extension
    # than its neck height suggests. A longer stride would bury the torso.
    if anatomy.kind in (6,18):return (.354 if run else .272)*anatomy.metres
    if anatomy.kind==21:return .17 if run else .109
    if anatomy.kind=='breed7':return .33 if run else .24
    if anatomy.kind=='breed2':return .388 if run else .285
    length=min(map(reach,anatomy.legs))
    return length*((1.51 if run else 1.08) if anatomy.gait=='biped' else (1.72 if run else 1.08))


def pose(model, name, t):
    bones=model.bones
    kind=model.kind
    turns={}
    dd={}
    def rotate(b,x=0,y=0,z=0):
        if b in bones:turns[b]=angle(x,y,z)
    if model.gait=='hover':
        rotate('head',3.7*sin(tau*t),4*sin(2*tau*t),6*sin(tau*t))
        return turns,dd
    if model.gait=='hop':
        push=pulse(t,0,.31,.88) if name=='dodge' else 0.
        land=pulse(t,.55,.856,1.) if name=='dodge' else 0.
        breathe=sin(tau*t) if name=='idle' else 0.
        rotate('chest',0,-18*push+17*land-1.8*breathe)
        rotate('head',0,6*push+2*breathe,-4*breathe)
        for s in ('.L','.R'):
            rotate('thigh'+s,0,73*push-16*land)
            rotate('shin'+s,0,-58*push+13*land)
            rotate('foot'+s,0,-21*push+7*land)
            rotate('upper_arm'+s,0,-29*push+17*land)
            rotate('forearm'+s,0,-6*push+23*land)
            rotate('hand'+s,0,24*push-16*land)
        return turns,dd
    if model.gait=='fly':
        roost=kind=='crow' and name=='idle'
        flap=sin(tau*t)
        rotate('head',-2.4*flap,5*flap,14*flap if roost else 0)
        rotate('tail',0,5*flap)
        for d,s in ((-1,'.L'),(1,'.R')):
            # Mirrored local wing pivots. The world flight path remains in UE.
            bias=-14 if kind=='moth' else 0
            amplitude=51 if kind in ('crow','rook') else 49 if kind=='moth' else 52
            if roost:
                rotate('wing'+s,-d*8,0,d*(67+2*flap))
                rotate('wing.tip'+s,0,0,-d*154)
            else:
                rotate('wing'+s,d*(amplitude*flap+bias))
                rotate('wing.tip'+s,d*7.5*sin(tau*t-.87))
        return turns,dd
    walk=name in ('walk','run')
    run=name=='run'
    swing=cos(tau*t) if walk else 0.
    sway=sin(tau*t) if walk else 0.
    breathing=sin(tau*t) if name=='idle' else 0.
    strike=name in ('attack','skill','cast')
    draw=pulse(t,0.,.237,.40) if strike else 0.
    hit=pulse(t,.237,.40,.78) if strike else 0.
    follow=pulse(t,.40,.615,.98) if strike else 0.
    brace=pulse(t,.02,.42,.92) if name=='guard' else 0.
    recoil=pulse(t,0.,.235,1.) if name=='hit' else 0.
    leap=pulse(t,0.,.40,.985) if name=='dodge' else 0.
    fold=smooth(t) if name=='death' else smooth(1.-t) if name=='rise' else 0.
    feint=draw+.46*brace
    beast=model.gait in ('trot','crawl')
    heavy=kind in (3,5,12,15,16,18,20,21,22,23,24,'regent','breed4')
    caster=name in ('skill','cast') or model.gait=='float'
    reach=stride(model,run)
    speed=(1.35 if run else 1.) if walk else 0.
    length=max(.19,bones['pelvis'][1].z)
    breath=(.014 if heavy else .018)*breathing

    pitch=(2.7 if heavy else 4.1)*speed-1.6*breathing-(9 if beast else 12)*draw
    pitch+=13*hit+5*follow-11*recoil+12*brace+16*leap+22*fold
    twist=(4 if beast else 8)*swing+(8 if caster else 15)*(hit-draw)-7*recoil
    roll=(2.1 if beast else 3.9)*sway+6*recoil-6*leap+9*fold
    if beast:
        # Retain the rigid distance between all four upper attachments.
        # With two front and two rear constraints the neck carries the thrust.
        pitch=.14*pitch
        twist*=.22
        roll*=.32
    if kind==2 and strike:
        # Keep the arrow in the target plane throughout the draw and loose.
        settle=1.-min(1.,draw+hit)
        pitch*=settle
        twist*=settle
    rotate('chest',roll,pitch,twist)
    rotate('head',-roll*.51,-pitch*.64+2.1*breathing-7*hit+9*fold,-twist*.84)
    if kind in (4,6,18,'breed2','breed7','breed8'):
        # Snout and jaw articulate independently of the horizontal footprint.
        bite=3.9 if kind in ('breed2','breed7') else 8.
        rotate('head',-roll*.51,-pitch*.64+2.1*breathing-14*draw+bite*hit+8*fold,-twist*.84)
    z=breath-.073*draw-.104*brace-.156*leap-.36*fold
    if walk:z-=.024+.056*swing*swing
    if kind in (6,18,21,'breed2','breed7'):z*=.28
    if kind=='breed4':z*=.41
    if model.gait=='float':
        z=.096+.052*breathing+.124*draw+.081*hit+.13*leap-.18*fold
        if walk:z+=.037*sin(tau*t)
    travel=V((.022*speed*sway-.041*recoil,.049*sway*(not beast),z))*length
    # All feet are solved in the same world frame, including the shoulder
    # movement of the front paws. Low pose when the stance spans full reach.
    feet=[]
    for a,b,c,delay,bend in model.legs:
        phase=(t+delay)%1.
        hip,knee,ankle=(bones[n][1] for n in (a,b,c))
        support=phase<.5
        target=ankle.copy()
        if walk:
            # Match world speed on both sides of contact. 50% duty in a
            # diagonal gait. A lift folds the knee, never scales the thigh.
            x=.25-phase
            if not support:
                u=2*phase-1
                x+=smooth(u)
                target.z+=length*(.32 if run else .217)*sin(pi*u)**2
            target.x+=x*reach
        if name=='dodge' and kind=='breed7':
            target.z+=.31*leap
        parent=turns['chest'] if bones[a][0]=='chest' else IDENTITY
        anchor=bones['chest'][1]
        base=anchor+parent@(hip-anchor)
        span=(hip-knee).length+(knee-ankle).length-.0006
        dx=target.x-base.x-travel.x
        dy=target.y-base.y-travel.y
        limit=target.z-base.z+sqrt(max(0.,span*span-dx*dx-dy*dy))
        travel.z=min(travel.z,limit)
        feet.append((a,b,c,bend,parent,base,hip,knee,ankle,target))
    dd['pelvis']=travel
    for a,b,c,bend,parent,base,hip,knee,ankle,target in feet:
        side=-1 if a.endswith('.L') else 1
        pole=V((bend,.18*side if beast else .04*side,0))
        if kind in (21,'breed1'):pole=V((-.093,side,.61))
        first,second=solve(hip,knee,ankle,base+travel,target,pole)
        turns[a]=parent.inverted()@first
        turns[b]=first.inverted()@second
        turns[c]=second.inverted()  # toe stays flat and keeps its local heading
    if not beast:
        for d,side in ((-1,'.L'),(1,'.R')):
            a,b,c='upper_arm'+side,'forearm'+side,'hand'+side
            if c not in bones:continue
            if kind==9:
                # One stock, two grip points. Both elbows tend toward the
                # body, the hands share the stock transform.
                joint,elbow,wrist=(bones[n][1] for n in (a,b,c))
                pivot=model.p(.295,0,1.078)
                bank=angle(0,-7*draw+4*hit-4*speed,0)
                offset=V((.045*draw-.051*hit,0,.088*draw+.06*hit))*model.metres
                first,second=solve(joint,elbow,wrist,joint,pivot+bank@(wrist-pivot)+offset,V((-.1,d*.29,-1)))
                turns[a]=first
                turns[b]=first.inverted()@second
                turns[c]=second.inverted()@bank
                continue
            if kind==2 and strike:
                # Bring both hands onto the bow plane. The arrow points along
                # +X at the event, with the nock behind and shaft over the grip.
                strength=min(1.,draw+hit)
                joint,elbow,wrist=(bones[n][1] for n in (a,b,c))
                goal=model.p(.483+.043*hit,-.024,1.118) if d<0 else model.p(.287-.083*hit,-.019,1.237)
                first,second=solve(joint,elbow,wrist,joint,wrist.lerp(goal,strength),V((-.2,.59*d,-1.)))
                turns[a]=first
                turns[b]=first.inverted()@second
                turns[c]=second.inverted()@angle(0,0 if d<0 else 80.6*strength,0)
                continue
            swing_weight=1 if d>0 or kind in (3,10,12,15,16,17,24,'breed4') or caster else .34
            lift=draw*(30 if heavy else 25)*swing_weight
            arm=-d*(17 if heavy else 22)*swing*speed+breathing*2
            fore=-5*abs(swing)-1.8*breathing
            hand=0.
            if caster:
                arm-=lift+hit*(44 if d<0 else 31)+11*follow
                fore-=draw*(17 if d<0 else 8)-hit*12
                hand=6*feint+16*hit
            else:
                arm-=lift+36*hit*swing_weight
                arm+=18*follow*swing_weight
                fore+=swing_weight*(-26*draw+21*hit+18*follow)
                hand=swing_weight*(-8*draw+38*hit+19*follow)
            if d<0 and kind in (0,1,5):
                arm=.49*arm-29*brace-15*hit
                fore=-12*brace+9*hit
                hand=35*brace
            if kind in (1,7,8,11,19,20,22,'regent') and d>0:
                # Keep long polearms clear of the floor on the recovery.
                hand-=.59*(arm+fore)
            if kind==24 and d>0:hand-=29*follow
            if kind in (16,'breed4'):
                arm=-d*14*swing*speed-71*draw-13*hit+8*follow
                fore=-31*draw+12*hit
                if kind=='breed4':arm-=18+12*speed
                hand=0.
            rotate(a,d*(2*breathing+10*draw+3*hit+5*recoil),arm-8*recoil+19*fold-16*brace,
                   d*(14*draw-13*hit)*swing_weight)
            rotate(b,0,fore+9*fold-6*recoil,-d*6*brace)
            rotate(c,0,hand+7*fold,-d*8*hit)
    for b in bones:
        left=-1 if b.endswith('.L') else 1
        offset=0. if b.endswith(('.L','.R')) else .81
        wave=sin(tau*t+offset) if walk or name=='idle' else 0.
        if b.startswith('tail'):
            rotate(b,0,4*wave+7*draw-(2 if kind=='breed2' else 8)*hit, (17 if '.tip' in b else 11)*wave+13*follow-7*hit)
        elif b.startswith('cape'):
            # Bind hem below the clasp. Motion away from the back is a
            # positive pitch around Y for a hanging bone. No cumulative drift.
            k=1. if '.tip' in b else .69
            train=2.1*wave+10*speed+8*leap+6*follow+3*draw
            if '.skirt' in b:train*=.33
            if kind in (0,2,24) and 'banner' not in b:
                train=-(3+.5*abs(train)+10*abs(swing))
            rotate(b,k*2.6*sway,k*train,k*(-4*sway+4*recoil))
        elif b.startswith('wing.claw'):
            # Each hook travels with the final flight membrane. A single
            # extra rotation here would send all four hooks around one tip.
            continue
        elif b.startswith('wing'):
            wing=sin(2*tau*t-.5*('.tip' in b)) if walk else .32*breathing
            if '.tip' in b:rotate(b,left*(2.4*wing+1.3*draw-.9*hit))
            else:rotate(b,left*(19*wing+20*draw-16*hit+12*fold),0,-left*(7*draw+15*fold))
        elif b.startswith('neck'):
            rotate(b,2*wave,4*wave-16*draw+18*hit+8*fold,left*(6*breathing+9*draw))
        elif b.startswith('jaw'):
            rotate(b,0,2+2*breathing+17*draw+12*hit+4*recoil,0)
        elif b.startswith('head.'):
            rotate(b,0,4*wave-12*draw+8*hit,left*(5*wave+13*hit))
        elif b=='pennant':rotate(b,4*wave,5*wave+7*hit,12*sway)
        elif b=='orb':rotate(b,8*breathing,11*hit,36*draw-42*hit)
        elif b.startswith('claw'):
            rotate(b,0,-18*draw+10*hit,left*(12*draw-9*hit))
        elif b.startswith('pincer'):
            rotate(b,0,0,left*(15*draw-6*hit)*(1 if 'outer' in b else -1))
        elif b=='lantern':rotate(b,0,32*hit-8*sway,-4*sway)
    return turns,dd


def animate(model, rig):
    actions={}
    tr=rig.animation_data_create()
    rest={b.name:b.matrix_local.to_quaternion() for b in rig.data.bones}
    special={'fly':('idle','walk') if model.key=='crow' else ('idle',),
             'hop':('idle','dodge'),'hover':('idle',)}
    for name,duration in TIMES.items():
        if name not in special.get(model.gait,TIMES):continue
        action=bpy.data.actions.new(model.key+'.'+name)
        action.use_fake_user=True
        actions[name]=action
        tr.action=action
        previous={}
        samples=[pose(model,name,i/duration) for i in range(duration+1)]
        rotating=set().union(*(sample[0] for sample in samples))
        for index,(rotations,translations) in enumerate(samples):
            for bone in sorted(rotating):
                obj=rig.pose.bones[bone]
                axis=rest[bone]
                q=axis.inverted()@rotations.get(bone,IDENTITY)@axis
                if bone in previous and q.dot(previous[bone])<0:q.negate()
                previous[bone]=q
                obj.rotation_mode='QUATERNION'
                obj.rotation_quaternion=q
                obj.keyframe_insert(data_path='rotation_quaternion',frame=1+index,group=bone)
            for bone,shift in translations.items():
                obj=rig.pose.bones[bone]
                obj.location=rest[bone].inverted()@shift
                obj.keyframe_insert(data_path='location',frame=1+index,group=bone)
        assert int(action.frame_range[1]-action.frame_range[0])==duration
    tr.action=actions['idle']
    return actions
