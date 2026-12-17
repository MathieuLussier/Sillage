"""Build the low-poly hill fort and modular equipment in metres. +X is north."""
from pathlib import Path
from math import cos,sin,tau
import random
R=random.Random(170)
from Stone import mesh,face,box,ring,drum,path,out
stone=0x59617a
oak=0x773f30
pale=0xcea16c
dark=0x362333
iron=0x273448
gold=0xf3ac44
fire=0xffb744
blue=0x3288a0
cloth=0xbf3342
mesh('Haven')
box(0,0,-.45,48,55,.39,0x344247)
for x in range(-12,17):
    for y in range(-19,19):
        flag=abs(x-1)<2 or abs(y)<2 or (x-1)**2+y*y<36
        shade=R.choice([0x75635d,0x82716b,0x7e6b62,0x736260]) if flag else R.choice([0x405958,0x485957,0x395456,0x425654])
        box(x,y+.5*(x%2),-.1,.975,.976,.077+R.random()*.012,shade)
for x,y in [(1,0),(-4,0)]:
    for rad,col in [(1.54,gold),(1.6,iron),(1.78,pale),(1.94,iron)]:
        path(x,y,.002,rad,rad+.045,32,col)
for s in (-1,1):
    for i in range(56):
        x=-9+.39*i
        drum(x,s*11.65,0,.225,.2,1.45,oak,6)
        drum(x,s*11.65,1.45,.2,0,.4,pale,6)
    for z in (.3,1.14):box(1.7,s*11.4,z,22,.1,.12,dark)
    for j in range(5):
        x,y=-6+j*3.9,s*10.8
        drum(x,y,0,.18,.13,2.4,dark)
        for z in (.1,1.9,2.35):drum(x,y,z,.27,.23,.13,gold)
        drum(x,y,2,.19,.19,.36,fire,6,2)
    for j in range(13):
        x,y=-7+j*1.55,s*(8.95+R.uniform(0,1.8))
        drum(x,y,-.1,.88,.46,.44,0x294443,7)
        for k in range(7):drum(x+R.uniform(-.43,.43),y+R.uniform(-.48,.48),.18,.09,0,R.uniform(.2,.5),R.choice([0xfacc5c,0x71955b,0x9bb669]),4)
def roof(x,y,z,w,d,h,color):
    for side in (-1,1):
        a=(x-d,y+side*w,z);b=(x+d,y+side*w,z)
        c=(x+d,y,z+h);f=(x-d,y,z+h)
        verts=[a,b,c,f]
        face(color,*(verts if side<0 else verts[::-1]))
        for i in range(1,5):
            t=i/5
            yy=y+w*side*(1-t)
            face(dark,(x-d,yy,z+t*h+.01),(x+d,yy,z+t*h+.01),(x+d,yy,z+t*h+.06),(x-d,yy,z+t*h+.06))
        for X in (x-d,x+d):
            face(pale,(X,y,z+h),(X,y+w*side,z),(X,y+w*side,z+.12),(X,y,z+h+.12))
    box(x,y,z+h,.22+d*2,.17,.13,gold)
    for s in (-1,1):
        X=x+s*(d-.15)
        face(oak,(X,y-w,z),(X,y+w,z),(X,y,z+h))
        box(X,y,z,.2,.15,h,dark)
def window(x,y,z):
    box(x,y,z,.12,.85,1,dark)
    box(x-.075,y,z+.09,.05,.69,.8,fire,.85)
    box(x-.11,y,z,.06,.065,1,oak)
    box(x-.11,y,z+.56,.06,.85,.07,oak)
    box(x-.11,y,z-.08,.26,.95,.15,pale)
for n,(name,shade) in enumerate([('Smithy',cloth),('Hall',0x38588f),('Outfit',0x287a77)]):
    mesh(name)
    # At the interaction point. The wall is 0.9 m beyond the threshold.
    box(2.9,0,-.04,4,4.8,3.28,0xbc8d67)
    for i in range(4):
        box(2.9,0,i*.24,4.25,5,.22,stone if i%2 else 0x495368)
    for y in (-2.34,-.79,.79,2.34):
        box(2.9,y,.65,4.32,.19,2.65,oak)
    for z in (.92,2.86,3.16):box(2.9,0,z,4.36,5,.14,dark)
    box(.8,0,0,.25,1.54,2.38,dark)
    for j in range(7):box(.64,(j-3)*.19,0,.1,.17,2.26,shade)
    for z in (.24,1.95):box(.54,0,z,.11,1.4,.12,iron)
    for s in (-1,1):
        window(.72,1.53*s,1.27)
        box(.46,.16*s,1.04,.09,.1,.17,gold,.45)
        drum(.11,s*2.08,0,.12,.105,2.54,dark)
        drum(.11,s*2.08,1.72,.19,.19,.32,fire,6,1.6)
        drum(.11,s*2.08,2.04,.23,0,.2,iron,6)
        box(.22,s*2.08,.05,.52,.52,.41,stone)
    roof(2.84,0,3.19,2.91,2.66,2.21 if n==1 else 1.7,shade)
    roof(.6,0,2.37,1.5,.93,.71,shade)
    for j in range(3):box(.35-.18*j,0,.025,1.16,2.2,.28-.08*j,stone)
    if n==0:
        box(2,-1.59,3.44,.99,.87,2.13,0x743939)
        box(2,-1.59,5.57,1.17,1.12,.25,stone)
        box(2,-1.59,5.83,.83,.78,.02,fire,1)
        box(-.35,-1.43,0,.64,1.02,.63,oak)
        box(-.35,-1.43,.63,.59,1.33,.27,iron)
    if n==2:
        for s in (-1,1):
            for i in range(3):
                y=s*(1.35+.23*i)
                box(-.52,y,.27,.065,.08,1.26,0xcad6df)
                box(-.52,y,1.31,.1,.3,.06,gold)
            box(-.4,s*1.56,0,.48,1,.67,oak)
    if n==1:
        drum(3,0,4,.81,.73,2.7,stone)
        drum(3,0,6.44,1.21,.08,1.57,shade)
        drum(3,0,8,.14,0,.6,gold)
mesh('Bazaar')
for x in (-1.05,1.05):
    for y in (-1,1):drum(x,y+1.7,0,.09,.08,2.17,oak)
for j in range(8):
    x=-1.39+j*.35
    c=cloth if j%2 else 0xffd692
    for s in (-1,1):
        face(c,(x,1.7,3),(x+.35,1.7,3),(x+.35,1.7+1.52*s,2.23),(x,1.7+1.52*s,2.23))
    box(x+.175,.18,1.96,.352,.06,.27,c)
box(0,.66,0,2.54,.8,.91,oak)
box(0,.66,.91,2.69,.92,.12,pale)
for i in range(11):
    x=-1.1+.22*i
    drum(x,.55,1.03,.11,.08,.22,(blue,cloth,gold)[i%3])
    drum(x,.55,1.25,.04,.04,.12,gold)
mesh('WarTable')
drum(0,0,0,.72,.45,.82,oak)
drum(0,0,.82,1.12,1.17,.18,dark,12)
drum(0,0,1,1.17,1.17,.05,gold,12)
drum(0,0,1.05,1.1,1.1,.04,0x317790,12)
box(0,0,1.1,1.03,1.52,.023,0xe3bb74)
for x,y in ((.28,.47),(-.12,-.31),(.09,-.61)):
    drum(x,y,1.13,.13,.08,.09,iron)
    drum(x,y,1.22,.025,.02,.39,oak)
    box(x,y+.1,1.47,.022,.19,.14,cloth)
mesh('Straw')
box(0,0,0,.19,.19,2,oak)
box(0,0,1.28,.2,1.73,.16,oak)
drum(0,0,.6,.41,.47,.96,pale)
for z in (.66,1.43):drum(0,0,z,.49,.49,.08,oak)
drum(0,0,1.56,.32,.28,.54,0xe2ac57)
for y in (-.105,.105):box(-.29,y,1.85,.09,.08,.07,dark)
for j in range(4):
    face(cloth if j%2==0 else 0xffda8e,*[(-.5-.01*j,cos(i*tau/12)*(.45-.11*j),1.09+sin(i*tau/12)*(.45-.11*j)) for i in range(12)])
mesh('CrestHelm')
drum(0,0,0,.348,.35,.165,0xcbc7b9)
drum(0,0,.165,.35,.06,.205,0x898d99)
for s in (-1,1):
    drum(0,s*.29,.05,.093,.022,.37,0xffdf94,5)
    box(.16,s*.245,-.19,.19,.11,.26,0xc9cdda)
box(.32,0,-.05,.058,.067,.3,0xffd985)
mesh('Pauldrons')
drum(0,0,0,.24,.29,.13,0xb9b6a7,7)
drum(0,0,.13,.292,.13,.16,0xffe5ad,7)
mesh('Sabatons')
drum(0,0,0,.183,.168,.21,0xb0acb6,7)
drum(0,0,.21,.183,.196,.047,0xffdc87,7)
mesh('Gem')
drum(0,0,-.12,.01,.088,.12,0xe8ffff,5,.55)
drum(0,0,0,.088,0,.11,0xcbfbff,5,.55)
mesh('GreatBlade')
box(0,0,.02,.048,.118,.93,0xd4efff)
box(0,0,0,.067,.42,.085,0xf4ca89)
drum(0,0,.93,.08,0,.23,0xccffff,4)
box(0,0,-.28,.073,.073,.29,0x71412a)
dest=Path(__file__).resolve().parents[1]/'Art/Haven.txt'
dest.write_text('\n'.join(out)+'\n',encoding='ascii')
print(len(out),'lines written to',dest)
