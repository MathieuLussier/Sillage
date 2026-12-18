"""Cut-stone vaults, reliquaries and regalia. Metres, +X toward the dais."""
from pathlib import Path
from math import sin,cos,tau,pi
from random import Random
from Stone import mesh,face,box,drum,path,out
rng=Random(180)
gold=0xe4ad55
bronze=0x916338
ink=0x141627
mortar=0x222339
pale=0xd6bc91
stone=[0x525779,0x424861,0x444965,0x595877,0x4d506c,0x444561]
gem=0x65ead7
def block(x,y,z,r,h,n=8):
    drum(x,y,z,r,r*.96,h*.92,rng.choice(stone),n,a=pi/n)
    drum(x,y,z+h*.92,r*.96,r*.91,h*.08,0x777690,n,a=pi/n)
def lamp(x,y,z):
    drum(x,y,z,.22,.31,.38,bronze)
    drum(x,y,z+.38,.26,.13,.33,0xff873a,6,1)
    drum(x,y,z+.71,.13,0,.22,0xffdf83,5,2)
mesh("Underhall")
box(0,0,-.5,65,66,.36,0x111222)
box(0,0,-.14,21,21,.05,mortar)
for i in range(-10,11):
    for j in range(-10,11):
        if i*i+j*j>184:continue
        rim=max(abs(i),abs(j))
        c=rng.choice(stone) if rim<9 else rng.choice([0x393347,0x282840])
        z=rng.uniform(-.036,-.02)
        box(i,j,-.09,.978,.978,.09+z,c)
        if rim==9:
            box(i,j,-.019,.95,.95,.006,ink)
            box(i,j,-.013,.24,.24,.006,bronze)
for rad in [2.34,2.49,6.45,6.6]:
    path(0,0,-.009,rad,rad+.055,48,bronze)
for s in [-1,1]:
    for j in range(-5,6):
        for swap in (0,1):
            x,y=(s*10.9,1.94*j) if swap else (1.94*j,s*10.9)
            high=1 if x<-9 else 3 if swap else 2
            for i in range(high):
                box(x,y,-.18+.71*i,1.3 if swap else 1.92,1.92 if swap else 1.3,.68,rng.choice(stone))
            z=high*.71-.19
            box(x,y,z,1.5 if swap else 1.91,1.91 if swap else 1.5,.13,ink)
            if j%3==0:
                block(x,y,z+.1,.72,1.1)
                drum(x,y,z+1.18,.81,.78,.13,gold)
                lamp(x,y,z+1.3)
            if j%2==0:
                for i in range(3):
                    xc,yc=x*1.3+rng.uniform(-1,1),y*1.3+rng.uniform(-1,1)
                    drum(xc,yc,-.12,rng.uniform(.22,.75),0,rng.uniform(.6,2.2),0x253151,5)
mesh("Archway")
for s in (-1,1):
    y=s*1.54
    for i in range(4):block(0,y,.59*i,.49,.59)
    for z in [0,.17,2.18,2.34]:drum(0,y,z,.6,.57,.14,bronze)
    box(-.435,y,.37,.095,.094,1.67,gold)
    lamp(-.43,y,1.36)
# Keystone arcade, with inlaid gold reveal
for i in range(13):
    a,b=i*pi/13+.006,(i+1)*pi/13-.006
    def arch(x,r,t):return (x,r*cos(t),2.45+r*sin(t))
    for x in (-.45,.45):
        face(rng.choice(stone),arch(x,1.12,a),arch(x,2.02,a),arch(x,2.02,b),arch(x,1.12,b))
    for r in (1.12,2.02):
        face(0x616483,arch(-.45,r,a),arch(.45,r,a),arch(.45,r,b),arch(-.45,r,b))
    face(gold,arch(-.46,1.19,a),arch(-.46,1.32,a),arch(-.46,1.32,b),arch(-.46,1.19,b))
box(-.49,0,3.42,.22,.52,.92,bronze)
box(-.63,0,3.57,.1,.27,.51,gem,2)
mesh("Coffer")
box(0,0,0,.81,1.29,.56,0x683341)
box(0,0,.56,.82,1.32,.21,0xab5334)
for z in [.01,.51,.78]:box(0,0,z,.89,1.39,.072,gold)
for y in [-.53,0,.53]:box(0,y,0,.87,.105,.87,bronze)
box(-.47,0,.39,.12,.3,.32,gold)
box(-.55,0,.46,.08,.16,.18,gem,1)
mesh("Spikes")
for i in range(-2,3):
    for j in range(-2,3):
        if i*i+j*j>5:continue
        drum(i*.67,j*.67,0,.2,0,.6+rng.random()*.54,0xffb49b,5)
mesh("Obelisk")
for z,rad,height,c in [(0,1.1,.22,ink),(.22,.97,.15,gold),(.37,.84,.39,0x494967),(.76,.88,.08,bronze),(.84,.7,1.33,0x343353),(2.17,.8,.18,gold),(2.35,.72,.19,mortar)]:
    drum(0,0,z,rad,rad,height,c,8)
for i in range(8):
    a=i*pi/4
    drum(.7*cos(a),.7*sin(a),.87,.043,.043,1.31,gem,5,1.45)
drum(0,0,2.63,.04,.5,.51,0x65bbe0,6,.72)
drum(0,0,3.14,.5,0,.92,gem,6,1.32)
mesh("Ruin")
block(0,0,0,.78,.28)
for i in range(17):
    a=rng.random()*tau;r=rng.uniform(.43,1.67)
    drum(r*cos(a),r*sin(a),0,.22,.17,rng.uniform(.1,.38),rng.choice(stone+[gold,gem]),5)
mesh("Diadem")
for i in range(10):
    a,b=i*tau/10,(i+1)*tau/10
    def tip(t,h,r=1):return (r*cos(t),r*sin(t),h)
    face(gold,tip(a,0),tip(b,0),tip(b,.2),tip(a,.2))
    face(pale,tip(a,.2),tip(b,.2),tip((a+b)*.5,.96 if i%2==0 else .61,1.17),g=.5)
    drum(*tip((a+b)*.5,.17),.094,0,.28,0xff873c,4,1.4)
mesh("Dais")
drum(0,0,-.39,42,42,.21,0x181423,64)
for i in range(64):
    a,b=i*tau/64+.001,(i+1)*tau/64-.001
    def point(r,t,z):return (r*cos(t),r*sin(t),z)
    for j in range(10):
        r=j*2+.01
        face(rng.choice(stone),point(r,a,-.033),point(r+1.97,a,-.033),point(r+1.97,b,-.033),point(r,b,-.033))
    face(bronze,point(2,a,-.024),point(13,(a+b)/2,-.024),point(2,b,-.024))
    if i%2==0:block(21.3*cos(a),21.3*sin(a),-.25,.97,.82)
for r in (2,3.1,7.6,9,9.45,13,18.8,19.8):
    path(0,0,-.014,r,r+.105,64,gold if r in (3.1,19.8) else bronze)
dest=Path(__file__).resolve().parents[1]/"Art/Vault.txt"
from Dynasty import build
out.extend(build())
dest.write_text("\n".join(out)+"\n",encoding="ascii")
print("Vault",len(out),"lines")
