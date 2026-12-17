"""Faceted landscape kit, coordinates in metres. Rebuild with Python 3, then SkyBake."""
from math import sin, cos, pi, sqrt
import random
from pathlib import Path
random.seed(35702)
U=random.uniform
pick=random.choice
tau=2*pi
out=(Path(__file__).resolve().parents[1]/'Art'/'Realm.txt').open('w')
def mesh(name):print('mesh',name,file=out)
def color(c,f=1):return tuple(max(0,min(255,int((c>>x & 255)*f))) for x in [16,8,0])
def tri(a,b,c,pig,g=0,f=1):
    print(*(round(q,5) for q in a+b+c),*color(pig,f),g,file=out)
def quad(a,b,c,d,k,g=0,f=1):
    tri(a,b,c,k,g,f)
    tri(a,c,d,k,g,f)
def ring(x,y,z,rx,ry,n=8,ph=0,w=0):
    return [(x+rx*cos(i*tau/n+ph)*U(1-w,1+w),y+ry*sin(i*tau/n+ph)*U(1-w,1+w),z) for i in range(n)]
def band(a,b,k,g=0,f=1,w=0):
    for j in range(len(a)):
        s=f*U(1-w,1+w)
        quad(a[j-1],a[j],b[j],b[j-1],k,g,s)
def cap(a,p,k,g=0,f=1,w=0):
    for j in range(len(a)):tri(a[j-1],a[j],p,k,g,f*U(1-w,1+w))
def trunk(x,y,z,r,t,h,k,n=8,g=0,shift=0,f=1):
    a=ring(x,y,z,r,r,n,shift)
    b=ring(x,y,z+h,t,t,n,shift)
    if t:
        band(a,b,k,g,f,.055)
        cap(b,(x,y,z+h),k,g,f)
    else: cap(a,(x,y,z+h),k,g,f,.05)
def block(x,y,z,a,b,h,k,g=0):
    lo=[(x+dx*a*.5,y+dy*b*.5,z) for dx,dy in [(-1,-1),(1,-1),(1,1),(-1,1)]]
    hi=[(xx,yy,z+h) for xx,yy,_ in lo]
    band(lo,hi,k,g)
    quad(*hi,k,g)
def jewel(x,y,z,a,b,h,k,g=0):
    lo=ring(x,y,z+h*.12,a*.79,b*.78,7,.33,.22)
    hi=ring(x,y,z+h*.61,a,b,7,.14,.23)
    band(lo,hi,k,g,.9,.1)
    cap(hi,(x+a*.17,y,z+h),k,g,1,.08)
    cap(lo[::-1],(x,y,z),k,g)
def at(r,t,z): return (cos(t)*r,sin(t)*r,z)
def sector(r,s,a,b,z,k,f):
    quad(at(r,a,z),at(s,a,z),at(s,b,z),at(r,b,z),k,0,f)
stone=0x79888b; white=0xabb1a1; dark=0x3d484b; gold=0xc68b43
mesh('Court')
# A depression and a raised bevel on each radial paving stone.
trunk(0,0,-1,58,58,.905,0x263032,64)
for row in range(19):
    r=row*1.18+.03
    n=max(12,int((r+.64)*4.24))
    for i in range(n):
        a=tau/n*(i+.39*(row%2)); b=a+tau/n
        z=U(-.035,-.026)
        value=U(.87,1.08)+.045*sin(a*5+row*.41)
        k=pick([0x526061,0x4e6060,0x536361,0x49595a,0x556263])
        if row in (2,7,16,17):k=0x435353
        gap=.009/max(r,.3)
        lo=[at(r,a+gap,-.09),at(r+1.16,a+gap,-.09),at(r+1.16,b-gap,-.09),at(r,b-gap,-.09)]
        hi=[at(r+.025,a+gap*4,z),at(r+1.132,a+gap*3,z),at(r+1.132,b-gap*3,z),at(r+.025,b-gap*4,z)]
        band(lo,hi,k,0,1.04)
        cap(hi,at(r+.58,(a+b)/2,z+.009),k,0,value,.033)
        if row in (2,7,16,17):
            sector(r+.06,r+.12,a+gap*4,b-gap*4,-.009,0x8e7d56,.87)
            sector(r+.93,r+1,a+gap*4,b-gap*4,-.009,0x8e7d56,.78)
            if i%2==0:
                q=at(r+.54,a+.44*(b-a),-.005)
                for t in [-1,1]:
                    tri(at(r+.22,a+.5*(b-a),-.004),at(r+.57,a+(.5+t*.15)*(b-a),-.004),at(r+.86,a+.5*(b-a),-.004),gold,0,.76)
        if random.random()<.37:
            ang=U(a,b)
            t0=at(r+.05,ang,-.009)
            t1=at(r+.56,ang+gap*14,-.009)
            tri(t0,at(r+.53,ang+gap*8,-.009),t1,0x354748)
            tri(t1,at(r+.53,ang+gap*8,-.009),at(r+.9,ang,-.009),0x354748)
for j in range(1060):
    ang=U(0,tau); r=U(.8,24)
    x,y,z=at(r,ang,-.013)
    if r<12 and j%4:continue
    for i in range(3):
        size=U(.02,.103)
        x+=U(-.19,.19);y+=U(-.17,.17)
        tri((x-size,y,z),(x+size,y+.04,z),(x,y+size,z+.019),pick([0x575e4d,0x748171,0x626858]))
mesh('Moss')
for j in range(105):
    x,y=U(-1,1),U(-.75,.75)
    z=U(.08,.39)*(1-.45*x*x)
    tri((x-.044,y,-.01),(x+.04,y,-.01),(x+U(-.12,.12),y+U(-.15,.15),z),pick([0x687841,0x415c40,0x597448,0x346043]))
for j in range(9):
    x,y=U(-1,1),U(-.76,.76)
    jewel(x,y,.11,.039,.055,.076,pick([0xe5c681,0x97b1ac]))
mesh('Grave')
for i in range(6):
    x,y=U(-1.1,1.1),U(-.66,.66)
    r=U(.32,.88)
    jewel(x,y,-.2,r,r*.72,r*U(1,1.7),pick([dark,stone,0x566564]))
mesh('Pine')
trunk(0,0,-.25,.44,.14,5.85,0x634132,8)
for i in range(5):
    x=.1*sin(i)
    a=ring(x,0,1.15+i*1.08,2.1-i*.29,1.93-i*.28,11,i*.4,.21)
    b=ring(x,0,1.84+i*1.09,1.7-i*.263,1.72-i*.24,11,i*.4,.16)
    band(a,b,0x164746,0,1,.12)
    cap(b,(x-.13,.1,4.4+i*.91),[0x21514a,0x286052,0x326155,0x37765e,0x508163][i],0,1,.17)
mesh('Elder')
trunk(0,0,-.18,.66,.28,5.6,0x613e32,9)
for i in range(8):
    t=i*.7854
    x,y,z=at(U(1,2.2),t,U(4.6,6.7))
    a=ring(0,0,2.1,.31,.32,6)
    b=ring(x,y,z,.16,.15,6)
    band(a,b,0x624234)
    jewel(x,y,z-1,1.82,1.72,2.65,pick([0x619047,0x3d7548,0x5e8242]))
jewel(0,0,5.4,2.2,2.1,2.8,0x759645)
mesh('Crystal')
for i in range(9):
    x,y,z=at(U(.15,1.35),i*2.4,0)
    r=U(.26,.68);h=U(1.2,4.9)
    b=ring(x*1.54,y*1.54,h,r*.68,r*.68,5,i)
    band(ring(x,y,-.2,r,r,5,i),b,0x674799,0,1,.21)
    cap(b,(x*1.68,y*1.68,h+.86),0xbd88f4,.32)
mesh('Spire')
for z,a,b,h,k in [(-.1,1.1,1.1,.46,dark),(.36,1,.92,.27,white),(.63,.84,.79,.42,stone),(1,.79,.72,2.78,stone),(1.08,.81,.81,.13,gold),(3.68,.79,.81,.2,gold),(3.88,.83,.97,.38,stone),(4.26,.99,.99,.2,white),(4.46,.83,.06,1.66,dark)]:
    trunk(0,0,z,a,b,h,k,8,0,.3927)
for j in range(8):
    t=j*tau/8
    x,y,z=at(.74,t,2.38)
    quad((x,y,1.45),at(.818,t+.18,2.49),at(.827,t,3.4),at(.818,t-.18,2.49),gold,.28)
mesh('Rampart')
for i in range(7):
    block(0,0,i*.65,1.25,5.94,.65,dark)
    for j in range(4):
        block(-.32,j*1.49-2.25,i*.65+.02,.8,1.44,.59,pick([stone,0x727c81,0x646f74]))
block(0,0,4.53,1.72,6,.21,white)
for j in range(4):block(0,j*1.5-2.27,4.74,1.51,.86,.85,stone)
mesh('Keep')
for z,a,b,h,k in [(-1,3.4,3.1,2,dark),(1,3,2.68,9,stone),(7,2.94,2.94,.4,white),(10,2.77,3.2,.66,white),(10.66,3.2,3.2,1,dark),(11.66,3.56,.07,6.4,0x234359),(17.9,.22,.02,1,gold)]:
    trunk(0,0,z,a,b,h,k,12,0,.262)
for j in range(12):
    t=j*tau/12
    for z in (2.5,8):
        x,y,_=at(2.88 if z==2.5 else 2.72,t,0)
        block(x,y,z,.35,.35,1.25,0xffad50,1)
    x,y,_=at(3.18,t,10.55)
    block(x,y,10.65,.85,.85,1.78,stone)
mesh('Standard')
trunk(0,0,-.12,.58,.4,.41,stone)
trunk(0,0,.24,.078,.053,4.94,0x986128)
trunk(0,0,5.18,.14,0,.54,0xf8bf63)
block(0,0,4.67,.1,2.05,.095,gold)
for j in range(10):
    y=(j-5)*.164
    def cloth(i,z):return (-.184+.107*sin(i*.87+z*.74),y+.164*i,z)
    for h in range(5):
        t=4.68-h*.49
        quad(cloth(0,t),cloth(1,t),cloth(1,t-.49),cloth(0,t-.49),gold if j in (0,9) or h==0 else 0x8d2039)
    tri(cloth(0,2.23),cloth(1,2.23),cloth(.5,1.68+.09*abs(j-4.5)),0xe6a957)
quad((-.36,0,2.44),(-.36,-.42,3.3),(-.36,0,4),(-.36,.42,3.3),0xffda79,.24)
mesh('Brazier')
for z,r,t,h,k in [(-.1,.63,.57,.38,dark),(.28,.49,.27,.62,stone),(.86,.32,.69,.38,0x473433),(1.23,.7,.69,.12,gold),(1.35,.57,.5,.09,0xfa6b17)]:
    trunk(0,0,z,r,t,h,k)
for j in range(6):
    x,y,z=at(.32,j*tau/6,1.4)
    trunk(x,y,z,.21,0,U(.45,1.17),0xff7a16,6,1.6)
trunk(0,0,1.39,.39,0,1.26,0xffc252,7,2.5)
mesh('Ridge')
for i in range(10):
    y=i*6-27;x=U(-5,5)
    h=U(14,27)
    a=ring(x,y,-5,11,11,8,.1,.25)
    b=ring(x+2,y+.4,h*.7,3,3,8,.1,.26)
    band(a,b,0x30455c,0,1,.13)
    cap(b,(x+3,y-1,h),0x798996)
mesh('fxSky')
for j in range(96):
    t=j/95
    rgb=[round(a+(b-a)*min(1,t*1.65)**.8) for a,b in zip((255,165,106),(32,55,91))]
    h=j-16
    quad((0,-120,h),(0,120,h),(0,120,h+1),(0,-120,h+1),(rgb[0]<<16)+(rgb[1]<<8)+rgb[2])
mesh('fxSlash')
for j in range(24):
    # Tapered crescent encompassing a 145 degree sweep
    t=j/24
    a=(t-.5)*2.5;b=a+2.5/24
    quad(at(1-.14*sin(t*pi),a,0),at(1,a,0),at(1,b,0),at(1-.14*sin((t+1/24)*pi),b,0),0xfff5d8)
exec(compile(Path(__file__).with_name('Floors.py').read_text(encoding='utf8'),'Floors.py','exec'))
out.close()
