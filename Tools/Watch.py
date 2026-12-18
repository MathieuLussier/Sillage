"""The watch, the blight and the siege. One metre per unit, camera from -X."""
from pathlib import Path
from math import cos,sin,pi,tau
from random import Random
from Stone import mesh, face, box, drum, out

rng=Random(4103)
stone=[0x3f485c,0x565775,0x69738b,0x594f66,0x74768a]
brass,light,dark=0xbf7436,0xffcf70,0x251d34
def pillar(x,y,height):
    for k in range(height):
        drum(x,y,k*.61,.52,.50,.585,rng.choice(stone),8,a=pi/8)
    for z in (0,.27,height*.61-.26):
        drum(x,y,z,.64,.6,.19,brass,8,a=pi/8)
        drum(x,y,z+.19,.6,.59,.05,light,8,.22,pi/8)
    box(x-.487,y,.51,.06,.135,height*.61-.86,0x2b2942)
    box(x-.538,y,.65,.05,.045,height*.61-1.2,light)
def pennant(y):
    for j in range(5):
        z=3.82-j*.51
        y0=y+.08*sin(j*1.5)
        y1=y+.08*sin((j+1)*1.5)
        for k in range(4):
            a,b=(k-2)*.18,(k-1)*.18
            def wave(v):return -.59+.05*cos(v*11+j)
            face((light,0x862031,0xbc2d44,brass)[k],
                 (wave(a),y0+a,z),(wave(b),y0+b,z),(wave(b),y1+b,z-.51+(.48*abs(b) if j==4 else 0)),
                 (wave(a),y1+a,z-.51+(.48*abs(a) if j==4 else 0)))
mesh('WatchTower')
for d in [-1,1]:
    y=d*1.43
    pillar(0,y,7)
    drum(0,y,4.23,.59,.44,.31,0x29354b)
    drum(0,y,4.54,.49,0,1.14,0x266576)
    drum(0,y,5.4,.13,0,.76,light,6,.4)
    pennant(y)
box(0,0,3.97,.59,3.33,.31,dark)
box(0,0,4.26,.78,3.42,.13,brass)
for j in range(3):
    z=4.38+j*.42
    w=1.5-j*.38
    for d in (-1,1):
        face([0x22616c,0x26818b,0x3b99a0][j],(-.64,w*d,z),(.64,w*d,z),(.5,(w-.5)*d,z+.47),(-.5,(w-.5)*d,z+.47))
        box(0,w*d,z,1.32,.072,.082,light)
    for x in (-.49,.49):
        face(0x243d58,(x,-w,z),(x,w,z),(x,w-.5,z+.46),(x,-w+.5,z+.46))
for x in [-.65,.65]:
    for n,c in [(1,light),(.71,0x0e3243),(.42,0x8df8de)]:
        a=x-(1-n)*.055
        face(c,(a,0,4.23),(a,n*.4,4.78),(a,0,4.78+n*.59),(a,-n*.4,4.78),g=.7)
drum(0,0,5.62,.28,0,1.17,light,6,.5)
mesh("CurfewBell")
# Local origin is the swing axle. The clapper clears the flared lip.
box(0,0,-.2,.34,2.49,.3,0x633729)
drum(0,0,-.45,.23,.12,.38,brass)
for z,r,t,h,c in [(-1.78,.97,.93,.13,light),(-1.65,.93,.71,.22,brass),(-1.43,.71,.59,.31,0xc47c32),(-1.12,.59,.5,.56,0xd99042),(-.56,.5,.19,.19,light),(-1.45,.74,.73,.07,light),(-.88,.58,.59,.065,light)]:
    drum(0,0,z,r,t,h,c,12,.15)
drum(0,0,-2.02,.09,.09,.32,dark)
drum(0,0,-2.19,.125,.23,.22,brass)
for j in range(12):
    a=tau*j/12
    drum(.611*cos(a),.611*sin(a),-1.25,.099,0,.29,light,5,.4)
mesh("IronGate")
for j in range(-5,6):
    y=j*.46
    box(0,y,.29,.18,.16,2.66,dark)
    drum(0,y,0,.012,.167,.42,brass,4)
    drum(0,y,2.93,.18,.01,.61,light,4)
    for z in [.62,2.27]:
        box(-.13,y,z,.15,.14,.15,light)
for z in [.57,2.22]:
    box(0,0,z,.22,5.16,.23,brass)
mesh("Briar")
for j in range(2):
    for k in range(9):
        def knot(i,side):
            t=i/9
            return (sin(t*9+j*pi)*.35+side*.095,5*t-2.5,.19+sin(t*5+j*2)*.26+j*.56+t*.25)
        a,b,c,d=knot(k,-1),knot(k,1),knot(k+1,1),knot(k+1,-1)
        for p,q in [(a,b),(b,c),(c,d),(d,a)]:
            face(0x69264b,p,q,(p[0],p[1],p[2]+.19),(q[0],q[1],q[2]+.19))
        face(0xb93555,*[(v[0],v[1],v[2]+.19) for v in (a,b,c,d)])
        drum(a[0],a[1],a[2]+.13,.148,0,rng.uniform(.29,.61),0xff6c51,5,.2)
mesh("RookWing")
face(0x201931,(0,0,0),(.19,.34,.085),(.075,.64,0),(-.19,.33,-.09),(-.18,0,-.08))
for k in range(4):
    face(0x281938,(-.02,.27+k*.08,0),(.09,.41+k*.08,0),(-.24+k*.04,.59+k*.08,-.10))
dest=Path(__file__).resolve().parents[1]/'Art/Watch.txt'
dest.write_text('\n'.join(out)+'\n',encoding='ascii')
print('Watch',len(out),'lines')
