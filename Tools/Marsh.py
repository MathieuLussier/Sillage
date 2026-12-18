"""Low-poly wetland kit in metres. Regenerate with python Tools/Marsh.py, then SkyBake -MarshOnly."""
from math import sin,cos,sqrt,tau
from random import Random
from pathlib import Path
from collections import Counter

rng=Random(60218)
pick=rng.choice
rnd=rng.uniform
faces=[]
counts=Counter()
def begin(name):
    global part
    part="Marsh"+name
    faces.append("mesh "+part)
def add(p,q):return tuple(a+b for a,b in zip(p,q))
def mul(p,s):return tuple(a*s for a in p)
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(p):return mul(p,1/sqrt(sum(x*x for x in p)))
def polar(a,r,h):return (r*cos(a),r*sin(a),h)
def tri(c,a,b,d,e=0):
    faces.append(' '.join(f'{v:.4f}' for p in (a,b,d) for v in p)+f' {c>>16} {c>>8&255} {c&255} {e}')
    counts[part]+=1
def ring(p,u,v,n):
    return [add(p,add(mul(u,cos(i*tau/n)),mul(v,sin(i*tau/n)))) for i in range(n)]
def beam(a,b,r,t,c,n=5,e=0):
    w=norm(add(b,mul(a,-1)))
    u=norm(cross(w,(0,0,1) if abs(w[2])<.9 else (1,0,0)))
    v=cross(w,u)
    A=ring(a,mul(u,r),mul(v,r),n)
    B=ring(b,mul(u,t),mul(v,t),n)
    for i in range(n):
        tri(c,A[i-1],A[i],B[i],e)
        if t:
            tri(c,B[i],B[i-1],A[i-1],e)
            tri(c,B[i-1],B[i],b,e)
def bud(p,r,h,colors,n=6,e=0):
    loop=ring(p,(r,0,0),(0,r,0),n)
    for j in range(n):
        tri(pick(colors),loop[j-1],loop[j],add(p,(0,0,h)),e)
        tri(colors[0],loop[j],loop[j-1],add(p,(0,0,-.65*h)),e)
def leaf(a,b,w,c):
    o=add(mul(a,.46),mul(b,.54))
    tip=add(o,(0,0,.055))
    tri(c,a,add(o,w),tip);tri(c,a,tip,add(o,mul(w,-1)))
    tri(c,tip,add(o,w),b);tri(c,tip,b,add(o,mul(w,-1)))
wood=[0x302531,0x493342,0x63453b,0x996949]
greens=[0x10293a,0x16423f,0x266556,0x468765,0x8da653]
gold=0xffb846
begin('Cedar')
# Buttressed roots, crooked trunk and a broken canopy with trailing moss.
beam((0,0,-.6),(.31,-.15,2.4),.91,.46,wood[1],8)
beam((.31,-.15,2.4),(-.24,.17,5.3),.5,.24,wood[2],7)
for i in range(7):
    a=tau*i/7
    beam(polar(a,.18,1.36),polar(a,1.85,-.34),.44,.10,pick(wood[:3]),4)
    tip=polar(a,rnd(1.25,2.16),rnd(3.38,5.47))
    beam((.24,-.09,2.06+i*.22),tip,.25,.09,wood[2],4)
    bud(tip,rnd(1,1.6),1.12,greens[:4],7)
    bud(add(tip,(.18,-.21,.64)),1.25,.83,greens[1:],6)
    for j in range(3):
        top=add(tip,polar(a+j*.66-.6,.97,.18))
        end=add(top,(.05,rnd(-.26,.26),-rnd(1.05,2.72)))
        tri(pick(greens[1:4]),top,add(top,polar(a+1.57,.21,.12)),end)
bud((-.2,0,5.7),2.08,1.35,greens[1:],8)
begin('Root')
for i in range(4):
    u=i*.22
    a=(-1.85+.18*i,u,-.36);b=(-.32,u-.14,1.04-i*.17);c=(.94,.5*u,.19)
    beam(a,b,.33,.24,pick(wood[:3]));beam(b,c,.24,.13,wood[2])
    beam(c,(2.21,.75-u,-.47),.14,.05,wood[1])
    bud(b,.31,.17,greens[1:],5)
begin('Orchid')
for i in range(9):
    a=i*tau/9
    leaf((0,0,.03),polar(a,.67,.13),polar(a+1.57,.23,0),pick(greens[1:]))
    leaf((0,0,.16),polar(a,.4 if i%2 else .29,.42 if i%2 else .54),polar(a+1.57,.14,0),pick([0xf29bd6,0xe3628c,0xffd2c3]))
bud((0,0,.42),.14,.14,[0xffd36f],6,2)
begin('Lantern')
beam((0,0,-.29),(0,0,1.88),.09,.066,wood[2])
beam((0,-.14,1.65),(0,.55,1.98),.064,.04,wood[3])
beam((0,.45,1.46),(0,.45,1.94),.016,.016,wood[0],4)
beam((0,.45,1.03),(0,.45,1.51),.129,.158,0xffb344,6,3.9)
for z in (1.01,1.51):beam((0,.45,z),(0,.45,z+.13),.21,.1,0x634135,6)
for i in range(4):
    p=polar(i*1.57,.15,0)
    beam(add(p,(0,.45,1)),add(p,(0,.45,1.58)),.019,.019,wood[2],3)
begin('Lodge')
for x in [-1.6,1.6]:
    for y in [-2.1,2.1]:beam((x,y,-1.7),(x,y,3.5),.18,.12,wood[2])
    for i in range(9):beam((x,-2.24,.31+i*.31),(x,2.24,.31+i*.31),.215,.21,pick(wood),5)
for sign in [-1,1]:
    for i in range(9):beam((-1.8,sign*2.08,.31+i*.31),(1.8,sign*2.08,.31+i*.31),.21,.21,pick(wood[1:3]),5)
    for i in range(8):
        z=2.61+i*.28
        x=sign*(2.29-.3*i)
        beam((x,-2.66,z),(x,2.66,z+.12),.33,.32,pick([0x244250,0x426859,0x395653,0x3d765d]),6)
    for i in range(3):beam((-1.84,sign*1.13+(i-1)*.24,1.25),(-1.84,sign*1.13+(i-1)*.24,2.21),.124,.116,0xff9834,4,2.8)
for j in range(6):
    beam((-1.81,-.45+.18*j,.19),(-1.81,-.45+.18*j,2.21),.13,.12,pick(wood[:2]))
    beam((-2-.27*j,-2.5,.14),(-2-.27*j,2.5,.14),.21,.21,wood[3],4)
beam((.35,.72,3.4),(.35,.72,5.76),.34,.29,0x52424a,5)
begin('Cap')
for j in range(5):
    x,y,h=polar(j*2.37,.37 if j else 0,rnd(.28,.51) if j else .81)
    beam((x,y,-.11),(x,y,h),.067,.049,0xb69a77)
    bud((x,y,h),h*.51,h*.32,[0x1db5b1,0x5cdbbc,0x88ffd0],7,.63)
begin('Rush')
for j in range(14):
    a=j*2.4
    p=polar(a,rnd(0,.52),-.23)
    h=rnd(.52,1.21)
    q=add(p,polar(a,rnd(.12,.48),h))
    tri(pick(greens[2:]),p,add(p,polar(a+1.57,.13,0)),q)
    if j%4==0:
        t=add(p,(0,0,h*1.3))
        beam(p,t,.016,.012,0xaba353,3)
        beam(t,add(t,(0,0,.26)),.057,.048,0xb46a3a,4)
begin('Gate')
for sign in [-1,1]:
    y=sign*2.85
    for i in range(6):
        z=i*.61
        beam((0,y,z-.28),(0,y,z+.3),.69 if i%4==0 else .55,.61,pick([0x354355,0x5a5763,0x667374]),6)
    beam((0,y,3.34),(0,y,4.95),.68,0,0x405560,6)
    for i in range(6):
        p=(0,y*(1-i/6),2.94+sin(i*.26)*1.61)
        q=(0,y*(1-(i+1)/6),2.94+sin((i+1)*.26)*1.61)
        beam(p,q,.38,.37,0x53616a if i%2 else 0x374755)
        beam(add(p,(-.35,0,0)),add(q,(-.35,0,0)),.05,.05,0xac9567,4)
    bud((-.53,y,2.76),.21,.54,[0x63ffc9],5,1.3)
bud((0,0,4.6),.48,.85,[0x865285,0xbd7a9b,0xffc36b],5,.23)
assert len(counts)==8
(Path(__file__).resolve().parents[1]/'Art/Marsh.txt').write_text('\n'.join(faces)+'\n',encoding="ascii")
print(counts)
