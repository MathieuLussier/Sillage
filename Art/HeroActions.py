"""Editable guardian clips, in place. World travel, aiming and hits belong to Flight.
HeroRigs.py builds a 30 Hz authoring scene. Key timings include frame 1 and
the end sample. Attack, cast and skill contact at exactly 40% of their cycle.
"""
from math import sin,cos,pi,tau,radians,sqrt
from mathutils import Quaternion as Q, Vector as V
import bpy
import json

LENGTHS={'idle':90,'walk':32,'run':20,'attack':20,'cast':30,'skill':25,
         'dodge':15,'hit':12,'guard':20,'death':30,'rise':30}
# pitch of upper arm, bend at elbow, wrist, sweep, and chest twist in degrees.
# Positive pitch around Y sends a hanging arm back and tips a staff forward.
# A second column of poses drives the free hand, e.g. the ranger's bow.
STRIKE=[
    (-43, 27, 41,-42,-31,   6,-20,-14), # knight, lateral sword stroke
    (-46, 27, 53,-17,-19,   5,-28,-12), # dwarf, driven axe
    (-16,-22,  8,-33, 22, -53, 41, 18), # ranger, left leads
    (-29, 16, 22,-12,-15,  -8,-31, 23), # mage, aim crystal
    (-38, 20, 52, -9,-12,  -7,-14,-16), # paladin, hammer
    (-33,  6, 30,-45,-30, -15,-11, 31), # ravager, two axes
    (-22,  0,  7, -9, 12, -37, 18, 28), # oracle, disc first
    (-42, 22, 38,-48,-37,   9,-15,-26), # reaper, scythe
    (-26,  6, 29,-18,-18, -34, 10, 21), # necromancer, skull and staff
]
STYLE=[1,.76,1.16,.88,.73,1.19,.86,1.07,.82]
SIDES=(('.L',-1),('.R',1))
I=Q()

def xyz(x=0,y=0,z=0):
    return Q((0,0,1),radians(z))@Q((0,1,0),radians(y))@Q((1,0,0),radians(x))

def ease(t):
    t=min(1,max(0,t))
    return t*t*(3.-2*t)

def pulse(t,a,b,c):
    return ease((t-a)/(b-a))*(1-ease((t-b)/(c-b)))

def feet(rest,s,hip,ankle,roll):
    # Two links of constant length with a forward pole. This solves the
    # authoring pose. A separate world lock can correct the foot in game.
    a=rest['thigh'+s].head_local
    b=rest['shin'+s].head_local
    c=rest['foot'+s].head_local
    u=ankle-hip
    reach=u.length
    assert .12<reach<=(b-a).length+(c-b).length+1e-5,(s,reach,hip,ankle)
    e=u.normalized()
    f=V((1,.1 if s=='.R' else -.1,0))
    forward=(f-e*f.dot(e)).normalized()
    along=((b-a).length_squared-(c-b).length_squared+reach**2)/(2*reach)
    height=sqrt(max(0,(b-a).length_squared-along**2))
    knee=hip+along*e+height*forward
    thigh=(b-a).rotation_difference(knee-hip)
    shin=(c-b).rotation_difference(ankle-knee)
    return thigh,thigh.inverted()@shin,shin.inverted()@xyz(0,roll)

def movement(index,rest,clip,t):
    p=rest['pelvis'].head_local
    h=.82 if index==1 else 1.
    state={}
    speed=STYLE[index]
    locomotion=clip in ('walk','run')
    sprint=clip=='run'
    casting=clip in ('cast','skill')
    gait=cos(tau*t) if locomotion else 0
    swing=sin(tau*t) if locomotion else 0
    breath=sin(tau*t) if clip=='idle' else 0
    wind=pulse(t,0,.24,.4) if casting or clip=='attack' else 0
    land=pulse(t,.24,.4,.79) if casting or clip=='attack' else 0
    follow=pulse(t,.4,.54,.98) if casting or clip=='attack' else 0
    effort=land+.35*follow
    defend=pulse(t,0,.29,1) if clip=='guard' else 0
    dodge=pulse(t,0,.39,1) if clip=='dodge' else 0
    hurt=pulse(t,0,.17,1) if clip=='hit' else 0
    fall=ease(((1-t if clip=='rise' else t)-.04)/.73) if clip in ('death','rise') else 0
    # Transfer weight over the support leg. Front-load the catch after impact.
    direct=.055*effort-.031*wind+.06*dodge-.065*hurt+.058*fall
    lateral=(-.035 if not sprint else -.057)*swing+.027*wind-.038*effort
    vertical=-.018-.049*wind-.069*land-.023*follow-.141*dodge-.096*hurt-.248*fall-.027*defend
    if locomotion:vertical=-.017-(.101 if sprint else .052)*gait**2
    hiprot=xyz(-2.6*swing,0,4.7*gait-5.8*wind+6.7*land)
    state['pelvis']=hiprot
    targets={}
    for s,sign in SIDES:
        a=rest['thigh'+s].head_local
        b=rest['shin'+s].head_local
        c=rest['foot'+s].head_local
        shift=p+hiprot@(a-p)-a
        # .L contact starts at phase 0, .R at .5. Half a stride per stance.
        phase=(t+(.5 if sign>0 else 0))%1
        roll=dx=dz=0.
        if locomotion:
            step=(.74 if sprint else .53)*h
            if phase<=.5:
                dx=(.5-phase*2)*step
            else:
                v=phase*2-1
                dx=(ease(v)-.5)*step
                dz=(.276 if sprint else .152)*h*sin(pi*v)**1.3
                roll=(29 if sprint else 19)*sin(tau*v)*sin(pi*v)
        ankle=c+V((dx,0,dz))
        hip=a+shift+V((direct,lateral,0))
        # Lower the pelvis before either knee could invert or hyperextend.
        limit=(b-a).length+(c-b).length-.003
        flat=(ankle.x-hip.x)**2+(ankle.y-hip.y)**2
        vertical=min(vertical,(ankle.z+sqrt(limit*limit-flat)-hip.z)/h)
        targets[s]=hip,ankle,roll
    delta=V((direct,lateral,vertical*h))
    for s,sign in SIDES:
        hip,ankle,roll=targets[s]
        thigh,shin,foot=feet(rest,s,hip+V((0,0,delta.z)),ankle,roll)
        state['thigh'+s]=hiprot.inverted()@thigh
        state['shin'+s]=shin
        state['foot'+s]=foot

    primary=STRIKE[index]
    rotate=primary[4]*(effort-.72*wind)
    pitch=1.8*breath+6*land-7*wind+5*follow+23*dodge-11*hurt+24*fall+8*defend
    if locomotion:pitch+=(14 if sprint else 6)+1.9*swing*swing
    twist=rotate-11*gait+9*hurt+12*fall+14*dodge
    state['chest']=xyz(3*swing+3*wind-5*hurt-7*fall,pitch,twist)
    state['head']=xyz(-1.8*swing-7*hurt,-.63*pitch+34*fall+3*land,-.74*twist)
    for s,sign in SIDES:
        right=sign==1
        # Oppose the stance leg. Preserve a steady grip even with long staves.
        forward=-sign*gait*(21 if sprint else 13)*speed
        reach=primary[0] if right else primary[5]
        bend=primary[1] if right else primary[6]
        wrist=primary[2] if right else -7
        cross=primary[3] if right else primary[7]
        if casting:
            focus=(clip=='cast')==right
            if index in (2,6,8):focus=not focus
            if focus:
                reach,bend,wrist,cross=(-47,5,7,-sign*24)
            else:
                reach,bend,wrist,cross=(-6,-28,-7,sign*19)
            if clip=='skill':
                cross+=sign*14
                wrist-=10
        clavicle=sign*(3*breath+7*wind-7*land+4*swing+8*dodge-8*fall)
        state['clavicle'+s]=xyz(clavicle,0,sign*(4*wind-4*land))
        shoulder=forward+(.8 if right else -1.4)*breath+reach*effort+17*wind+22*dodge+15*hurt-14*fall
        if locomotion:shoulder-=pitch
        elbow=bend*effort-36*wind-18*dodge-30*hurt-22*fall
        if locomotion:elbow+=(-17 if sprint else -8)+.28*forward
        sweep=cross*(land+.63*follow)-cross*.59*wind+sign*(7*dodge+5*fall)
        palm=wrist*effort-11*wind-7*hurt+8*fall
        if locomotion:palm-=.89*forward
        if index in (2,3,6,7,8) and right:
            if locomotion:elbow-=15 + .6*max(forward,0)
            elbow-=11*fall+8*hurt
            palm+=48*fall
        if index==2 and not right:elbow-=23*fall
        if not right:
            shoulder-=24*defend
            elbow-=13*defend
            sweep+=23*defend
        # Keep the outer edge of large axe heads and tall staves clear of
        # horns and headwear. Rotate the grip, never translate the item.
        out=0.
        if index==1:
            if right and not casting:out=10*effort
            else:sweep-=18*defend
        if index==2 and not right and clip=='skill':
            out=12*effort
            palm+=23*effort
        if index==8 and right and sprint:
            out=7+6*max(0,-gait)
            palm+=13+4*max(0,-gait)
        if right and index in (3,4,5,8):
            out+=14*wind+9*hurt
            palm+=23*wind+18*hurt
            if index==4 and casting:
                out+=17*effort
                palm+=12*effort
        state['upper_arm'+s]=xyz(sign*(5*wind+12*dodge+7*follow+out),shoulder,sweep*.58)
        state['forearm'+s]=xyz(0,elbow,sweep*.42)
        wristroll=sign*(4*wind-1.6*out)
        if right and index==1 and clip=='attack':wristroll=37*effort
        state['hand'+s]=xyz(wristroll,palm,sign*5*land)
        state['weapon'+s]=I
    # Three delayed, diminishing waves along the cloth. Collar vertices stay on
    # the chest. Rear bias keeps the return stroke away from the lower legs.
    for n in range(3):
        delay=.047*n
        x=t-delay
        wave=sin(tau*(x-.13))*1.6 if clip=='idle' else 0
        if locomotion:wave=(8 if sprint else 5.5)+3.6*sin(tau*(2*x-.1))
        if casting or clip=='attack':wave=7*pulse(x,.18,.47,.91)
        if clip=='dodge':wave=14*pulse(x,.01,.42,.88)
        if clip=='hit':wave=7*pulse(x,0,.28,.87)
        pitch_cloth=wave+(11-9*fall+8*hurt+9*wind if n==0 else -7*fall)
        state['cape'+str(n)]=xyz(.23*wave+1.8*gait,pitch_cloth,-.21*twist)
    return state,delta

def animate(index,rig,objects):
    rest=rig.data.bones
    clips={}
    tr=rig.animation_data_create()
    axes={b.name:b.matrix_local.to_quaternion() for b in rest}
    for name,length in LENGTHS.items():
        act=bpy.data.actions.new(f'hero{index}.{name}')
        act.use_fake_user=True
        clips[name]=tr.action=act
        if name in ('attack','cast','skill'):
            act.pose_markers.new('contact').frame=1+int(.4*length)
        previous={}
        # Author IK each frame during locomotion and every other frame during
        # long clips. Explicitly key the release and downbeat.
        keys=set(range(0,length+1,1 if length<=32 else 3))
        keys.add(length)
        for j in sorted(keys):
            state,delta=movement(index,rest,name,j/length)
            for bone in rig.pose.bones:
                key=bone.name
                if key in ('root','weapon.L','weapon.R'):continue
                axis=axes[key]
                value=axis.inverted()@state[key]@axis
                if key in previous and previous[key].dot(value)<0:value.negate()
                previous[key]=value
                bone.rotation_mode='QUATERNION'
                bone.rotation_quaternion=value
                bone.keyframe_insert('rotation_quaternion',frame=1+j,group=key)
                if key=='pelvis':
                    bone.location=axis.inverted()@delta
                    bone.keyframe_insert('location',frame=1+j,group=key)
    tr.action=clips['idle']
    bpy.context.scene.frame_set(1)
    return clips

def check_poses(index,rig,objects,actions,out):
    basis={b.name:b.matrix_local.inverted() for b in rig.data.bones}
    report={}
    for name,action in actions.items():
        rig.animation_data.action=action
        steps=LENGTHS[name]
        frames=[]
        first=None
        for j in range(steps+1):
            bpy.context.scene.frame_set(1+j)
            deps=bpy.context.evaluated_depsgraph_get()
            ev=rig.evaluated_get(deps).pose.bones
            skin={b.name:b.matrix@basis[b.name] for b in ev}
            if not j:first=skin
            if j==steps and name in ('idle','walk','run'):
                gap=max(abs(m[y][x]-first[k][y][x]) for k,m in skin.items() for x in range(4) for y in range(3))
                assert gap<.0001,(index,name,'cycle',gap)
            samples={}
            for ob in objects:
                mesh=ob.evaluated_get(deps).data
                samples[ob.name]=min(v.co.z for v in mesh.vertices)
            for side,sign in SIDES:
                grip=ev['hand'+side].head
                socket=ev['weapon'+side].head
                assert (grip-socket).length<.00001
                a=ev['thigh'+side].head
                b=ev['shin'+side].head
                c=ev['foot'+side].head
                assert (b-(a+(c-a)*((b-a).dot(c-a)/(c-a).length_squared))).x>.005
            frames.append(samples)
        assert min(min(f.values()) for f in frames)>-.0001,(index,name,'below ground')
        assert all(abs(min(f['left'+str(index)],f['right'+str(index)]))<.0001 for f in frames),(index,name,'no planted foot')
        report[name]={'frames':len(frames),'floor':{k:round(min(f[k] for f in frames),5) for k in samples},
                      'largest_support_gap':round(max(min(f['left'+str(index)],f['right'+str(index)]) for f in frames),6)}
    print('HERO',index,sum(x['frames'] for x in report.values()),'poses checked',flush=True)
    (out/f'hero{index}.json').write_text(json.dumps(report,indent=2))
