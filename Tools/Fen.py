"""Gloamfen. Facet-painted pieces in metres, including the falloff mesh for luminous vapour."""
from math import cos,sin,pi,tau
from pathlib import Path
from random import Random
from Stone import mesh, face, box, drum, out, ring
rng=Random(5441)
rand,pick=rng.uniform,rng.choice
bark=(0x292532,0x383045,0x392f39,0x443745,0x514056)
moss=(0x164043,0x235454,0x33675d,0x50815c,0x879350)
def point(a,r,z):
    return (r*cos(a),r*sin(a),z)
def tube(nodes,colors=bark,n=6):
    for j,(x,y,z,r) in enumerate(nodes):
        now=ring(x,y,z,r,n,.1*j)
        if j:
            for i in range(n):face(colors[i%len(colors)],prev[i-1],prev[i],now[i],now[i-1])
        prev=now
    if r:face(colors[-1],*prev)
def tuft(x,y,z,w,h):
    a=rand(0,pi)
    base=ring(x,y,z,w*.68,7,a)
    top=ring(x,y,z+h*.57,w,7,a+.27)
    for j in range(7):
        face(pick(moss[:2]),base[j-1],base[j],top[j],top[j-1])
        face(pick(moss[1:4]),top[j-1],top[j],(x+.18*w,y,z+h))
        if j%2==0:
            u,v,t=top[j]
            for k in range(3):
                d=rand(.22,1.14)
                face(pick(moss[1:4]),(u+k*.13,v,t),(u+.12+k*.13,v,t),(u+.12+k*.13,v+.17,t-d))
for live in (True,False):
    mesh('Willow' if live else 'Snag')
    tube([(0,0,0,.82),(.07,0,.74,.55),(-.31,.13,2.4,.41),(.15,.08,3.53,.28),(-.17,0,4.9,.17),(.49,.13,6.2,0)],n=9)
    for k in range(8):
        a=k*2.4
        tube([(*point(a,1.93,-.19),.03),(*point(a+.22,1,.38),.18),(*point(a,.3,1.32),.26)],n=5)
        z=2.04+k*.36
        t=rand(1.32,2.26)
        tube([(-.15,.09,z,.21),(*point(a,1,z+.4),.16),(*point(a,t,z+.63),.085),(*point(a+.24,t+.1,z+1.7),.016)],n=5)
        tube([(*point(a,1,z+.4),.1),(*point(a-.42,1.16,z+1.1),.054),(*point(a-.65,1.42,z+1.47),.01)],n=4)
        x,y,h=point(a,t,z+.63)
        if live:tuft(x,y,h-.1,rand(.7,1.32),rand(.64,1.2))
        if k%3==0:
            drum(x,y,h-.94,.017,.016,.96,0x67806c,4)
            drum(x,y,h-1,.13,.05,.18,0xb4ffd5,5,1.5)
            drum(x,y,h-1.24,0,.13,.24,0x47edcd,5,1.2)
    if live:tuft(0,0,5.23,1.72,1.42)
mesh('Sedge')
for i in range(30):
    a=rand(0,tau)
    x,y,z=point(a,rand(.05,.52),-.07)
    l=rand(.24,.83)
    face(pick(moss),(x-.05,y,z),(x+.05,y+.04,z),(x+.26*cos(a),y+.26*sin(a),l))
    if i%10==0:
        drum(x,y,0,.023,.016,l+.20,0x88925c,4)
        drum(x,y,l,.048,.036,.21,0xeaa659,5)
mesh('Lily')
for i in range(8):
    x,y,z=point(i*2.4,.18*i,.006*i)
    edge=ring(x,y,z,rand(.18,.4),10,i)
    for k in range(1,10):face(pick(moss[:3]),(x,y,z+.03),edge[k-1],edge[k])
    if i==2:
        for k in range(7):
            a=k*.9
            face(0x91ede2,(x-.07,y,z),(x+.06,y+.05,z),(x+.21*cos(a),y+.21*sin(a),z+.18),g=.65)
mesh('FenGrave')
for i in range(3):
    box(0,0,i*.16,.78-.09*i,1.23-.11*i,.164,0x3a495b)
box(0,0,.4,.42,.78,1.33,0x526079)
box(0,0,1.59,.51,.97,.16,0x878991)
for k in [-1,1]:
    face(0x485472,(-.21*k,-.46,1.72),(-.21*k,.46,1.72),(-.21*k,0,2.09))
box(-.22,0,.72,.04,.12,.82,0x233142)
box(-.22,0,1.19,.04,.49,.094,0x233142)
box(-.25,0,1.13,.035,.097,.16,0x6dfccb,1.8)
for j in range(4):drum(-.34,rand(-.5,.5),.11,.17,.23,.31,pick(moss),6)
mesh('FenWater')
# Continuous edges and slightly raised ripples. Repeat at a 16 m pitch.
for x in range(8):
    for y in range(12):
        def corner(i,j):
            return (i*2-8,j*4/3-8,.025*sin(i*pi*.75)*sin(j*pi*.5))
        a,b,c,d=corner(x,y),corner(x+1,y),corner(x+1,y+1),corner(x,y+1)
        for tri in ((a,b,c),(a,c,d)):
            face(pick((0x173847,0x183947,0x193c49,0x183745)),*tri)
for k in range(42):
    x,y,z=rand(-7.3,7.3),rand(-7,7),rand(.035,.056)
    face(pick((0x2c5860,0x23515a,0x3e7775)),(x,y,z),(x+.068,y+.2,z),(x+.1,y+rand(.42,1.4),z))
mesh('Mire')
# Irregular patches of damp moss, litter and scree.
for i in range(42):
    a=rand(0,tau)
    x,y,z=point(a,rand(.03,1.55),rand(0,.022))
    pts=ring(x,y,z,rand(.055,.42),5,a)
    face(pick((0x22383a,0x293941,0x2a4342,0x304944,0x243138)),*pts)
for k in range(33):
    x,y,z=point(k*2.4,rand(.1,1.33),.032)
    face(pick((0x577354,0x789458,0x927246)),(x,y,z),(x+.072,y-.04,z),(x+.15,y+.08,z+.013))
mesh('fxGlimmer')
for i in range(8):
    a=ring(0,0,0,i/8,24)
    b=ring(0,0,0,(i+1)/8,24)
    for j in range(24):face(0xffffff,a[j-1],b[j-1],b[j],a[j])
mesh('WardenMask')
drum(0,0,-.23,.19,.31,.22,0xa8a695,7)
drum(0,0,-.01,.31,.27,.29,0xd7cfb0,7)
drum(0,0,.27,.27,.1,.1,0xb3bcad,7)
for d in (-1,1):
    box(.276,d*.133,.081,.09,.16,.13,0x131331)
    box(.329,d*.121,.08,.03,.091,.054,0x57ffca,1.7)
    for i in range(2):box(.18,d*(.036+.08*i),-.23,.1,.056,.13,0xc2b89a)
mesh('Cairn')
for j in range(5):drum(0,0,j*.24,.78-j*.092,.7-j*.092,.23,0x374051,7,a=.7*j)
for j in range(6):
    a=j*tau/6
    x,y,_=point(a,.38,0)
    tube([(x,y,1,.11),(*point(a,.48,1.42),.07),(*point(a,.69,1.76),0)],(0x766747,0xb98f53,0x745844),4)
drum(0,0,1.2,.27,.17,.3,0x45ffd9,6,2)
drum(0,0,1.48,.17,0,.68,0x8affdc,6,1.1)
dest=Path(__file__).resolve().parents[1]/'Art/Fen.txt'
# Each shoulder pivots independently around its original socket. Accessories
# stay with the hand which grips them. Keep the existing stride rig below the hips.
fleet=(dest.parent/'Fleet.txt').read_text(encoding='ascii')
for foe,start,length,right,left in [(0,680,952,64,0),(1,720,1012,40,68),
        (2,750,1074,28,112),(5,650,994,64,96),(7,686,968,30,44),
        (9,542,856,130,0),(10,692,996,60,60)]:
    rows=fleet.split(f'mesh foe{foe}\n')[1].split('mesh ')[0].splitlines()
    assert len(rows)==length
    for j in (0,92):
        cap=list(map(float,rows[start+j+12].split()[:9]))
        assert any(abs(x)<1e-5 and abs(z/y-(1 if j else -1)*5.575)<.01
                   for x,y,z in zip(cap[::3],cap[1::3],cap[2::3]) if y)
    tip=start+184
    l,r=rows[start:start+92],rows[start+92:tip]
    extra=rows[tip:tip+right+left]
    if foe in (2,10):
        l+=extra[:left];r+=extra[left:]
    else:
        r+=extra[:right];l+=extra[right:]
    torso=rows[184:start]+rows[tip+right+left:]
    assert len(l)+len(r)+len(torso)==len(rows)-184
    for index,faces in enumerate((torso,l,r)):
        out.append(f'mesh Reach{foe}_{index}')
        out.extend(faces)
dest.write_text(chr(10).join(out)+chr(10),encoding='ascii')
print(len(out),'lines')
