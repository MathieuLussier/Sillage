"""Act I. Authored triangles in local actor space. No external meshes."""
from math import sin,cos,pi
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'docs/art/coffre'))
import Modelage as base
from Modelage import add,faces,rgb,loft
night=0x090C1B
void=0x070719
wine=0x42122F
hem=0x831C40
black=0x181729
blue=0x2F3050
steel=0x535473
edge=0x9899BB
silver=0xC5CCE2
oro=0xD49547
brass=0x8C482C
mist=0x44EACC
hot=0xACFFDF

def ring(x,y,z,w,d,n=8):
    return [(x+w*cos(i*2*pi/n),y+d*sin(i*2*pi/n),z) for i in range(n)]
def shell(col,*rows,n=8):
    loft([ring(*r,n) for r in rows],col)
def spine(a,b,w,c,shade=None):
    from math import sqrt
    def cross(q,r):return (q[1]*r[2]-q[2]*r[1],q[2]*r[0]-q[0]*r[2],q[0]*r[1]-q[1]*r[0])
    def norm(q):
        l=sqrt(sum(k*k for k in q))
        return tuple(k/l for k in q)
    axis=norm(tuple(t-s for s,t in zip(a,b)))
    u=norm(cross(axis,(0,0,1) if abs(axis[2])<.85 else (0,1,0)))
    v=cross(axis,u)
    circle=[tuple(a[i]+j[i]*w for i in range(3)) for j in (u,v,[-s for s in u],[-s for s in v])]
    add(circle[::-1],c)
    for i in range(4):add([circle[i-1],circle[i],b],c if not shade or i%2 else shade)
def gem(x,y,z,w,h):
    rim=[(x,y-w,z),(x,y,z-h),(x,y+w,z),(x,y,z+h)]
    for j,c in enumerate([0x086671,0x17AD9D,mist,hot]):add([rim[j-1],rim[j],(x+.079,y,z)],c,.44)
def king(mode=2):
    # Pleated ceremonial train with a split, weightless hem.
    for i in range(12):
        a=pi*i/6
        def pt(t,z,w):return (cos(t)*w-.16*(1.4-z),sin(t)*w*1.21,z)
        low=.035+.09*(i%2)
        q=[pt(a-.265,low,.55),pt(a,low-.025,.614),pt(a+.265,low,.55)]
        for j in range(2):
            c=[hem,wine] if i in [0,5,6,7] else [blue,black] if i%2 else [black,night]
            b=pt(a+(j-.5)*.24,.96,.23)
            add([q[j],q[j+1],b],c[j])
            add([q[j],b,pt(a-.265,.97,.224)],black)
        add([q[1],pt(a-.22,.24,.485),pt(a,.19,.58)],brass if i%3==0 else steel)
    shell([night,blue,black,steel],(-.13,0,.14,.50,.562),(0,0,.95,.232,.256),(0,0,1.07,.234,.28),(0,0,1.39,.295,.422),(-.03,0,1.51,.15,.212))
    shell([brass,oro],(0,0,.87,.26,.295),(0,0,.932,.268,.302),(0,0,.965,.255,.29))
    for s in (-1,1):
        for j in range(3):
            y=s*(.17+j*.026);z=1.14+j*.102
            spine((.226,y,z),(.321,.024*s,z-.117),.051,edge,steel)
        # Back fins, alternate profiles used only in Blender studies.
        if mode==1:spine((-.19,.27*s,1.3),(-.49,1.28*s,1.55),.185,hem,brass)
        if mode==2:
            for j in range(3):
                spine((-.21,.36*s,1.29),(-.57,(.46+.245*j)*s,2.09-.182*j),.114,steel if j!=2 else brass,blue)
            add([(-.188,.334*s,1.48),(-.40,.717*s,1.55),(-.85,.70*s,.119),(-.72,.25*s,.23)],wine,flip=s<0)
            add([(-.405,.711*s,1.57),(-.414,.79*s,1.53),(-.868,.73*s,.12)],hem,flip=s<0)
    gem(.331,0,1.278,.093,.168)
    # A closed iron helm, with a dark face and a split spectral gaze.
    shell([night,black,blue,steel],(.064,0,1.397,.128,.135),(.083,0,1.52,.212,.215),(.061,0,1.759,.231,.231),(.01,0,1.87,.183,.181),(-.04,0,1.95,.054,.061))
    for s in (-1,1):
        def plate(pts,c,g=0):add([(x,y*s,z) for x,y,z in pts],c,g,flip=s<0)
        plate([(.332,0,1.48),(.195,.214,1.54),(.204,.203,1.79),(.34,0,1.827)],void)
        plate([(.337,.009,1.628),(.226,.19,1.714),(.282,.107,1.609)],mist,1.08)
        plate([(.332,.008,1.67),(.206,.20,1.813),(.339,.0,1.814)],edge)
        plate([(.34,.033,1.596),(.211,.202,1.574),(.25,.113,1.321)],steel)
        plate([(.341,.03,1.603),(.25,.113,1.32),(.329,.008,1.44)],black)
        for j in range(2 if mode==2 else 1):
            spine((-.025,.157*s,1.756),(-.17+j*.24,(.417-j*.10)*s,(2.36-j*.221) if mode==2 else 1.98),.109,oro if j==0 else edge,brass if not j else blue)
    spine((.285,0,1.754),(.05,0,2.178 if mode else 2.4),.106,oro,brass)
    spine((.328,0,1.735),(.358,0,1.427),.046,silver,steel)
    gem(.326,0,1.805,.039,.084)
def arm(s):
    y=.54*s
    shell([night,blue,steel],(.32,y,.927,.1,.109),(.295,y,1.138,.132,.151),(.027,.383*s,1.29,.179,.186),(0,.34*s,1.433,.202,.186))
    shell([blue,edge,steel],(0,.46*s,1.246,.24,.2),(0,.449*s,1.406,.296,.304),(-.04,.443*s,1.48,.271,.265),(-.068,.423*s,1.61,.092,.118))
    spine((0,.542*s,1.411),(-.104,.857*s,1.713),.138,edge,steel)
    for k in range(3):spine((.351,y+.055*(k-1),1.067),(.52,y+.08*(k-1),.917),.047,silver,edge)
    if s>0:
        shell([night,oro,steel],(.36,y,.115,.044,.044),(.36,y,1.715,.047,.047),(.36,y,1.822,.112,.115),(.36,y,1.965,.022,.022),n=6)
        for i in [-1,1]:
            spine((.36,y,1.78),(.36,y+i*.25,2.12),.092,brass,oro)
            spine((.36,y+i*.21,2.056),(.36,y+i*.14,2.396),.069,edge,steel)
        gem(.36,y,2.14,.108,.192)
def haft(a,b,r,c,trim):
    # Square cross-section around the local X axis.
    def rim(x):return [(x,0,r),(x,-r,0),(x,0,-r),(x,r,0)]
    u,v=rim(a),rim(b)
    add(u[::-1],trim)
    add(v,trim)
    for i in range(4):add([u[i-1],u[i],v[i],v[i-1]],c if i%2 else trim)

def throwing_axe():
    haft(-.54,.41,.047,0x682E21,0xA85829)
    for x in (-.55,-.38,.13,.34):haft(x,x+.045,.066,oro,brass)
    haft(-.51,-.38,.055,0x391B26,wine)
    for side in (-1,1):
        root=[(.16,.02*side),(.37,.02*side),(.45,.15*side),(.52,.304*side),
              (.34,.391*side),(.12,.407*side),(-.065,.35*side),(.124,.222*side)]
        for face in (-1,1):
            centre=(.24,.174*side,.093*face)
            for j,(a,b) in enumerate(zip(root[-1:]+root[:-1],root)):
                paint=[oro,brass,blue,steel,0xFFF2BA,silver,edge,blue][j]
                add([(*a,0),(*b,0),centre],paint,.14 if j in (4,5,6) else 0,flip=side*face<0)
            add([(.16,.12*side,.092*face),(.28,.13*side,.092*face),(.28,.27*side,.08*face)],0xBF3221,flip=side*face<0)

def quarrel():
    haft(-.46,.26,.038,0x90293D,0xFF9A53)
    spine((.16,0,0),(.56,0,0),.154,0xFFE6A7,0xFF4553)
    for d in (-1,1):
        add([(-.28,0,.025),(-.46,.146*d,.025),(-.535,.118*d,.025),(-.43,0,.025)],0xFF344F,.55,flip=d<0)

def ossuary():
    # A bevel blocks the original round highlight. The eye is a shallow
    # triangular ember behind the cheek and brow, recessed into the socket.
    for side in (-1,1):
        def p(x,y,z):return (x,y*side,z)
        rim=[p(.432,.032,1.553),p(.39,.172,1.626),p(.309,.225,1.575),
             p(.363,.188,1.446),p(.414,.079,1.442)]
        socket=[p(x+.009,abs(y)*.8+.023,z*.72+.428) for x,y,z in rim]
        for j in range(5):
            add([rim[j-1],rim[j],socket[j],socket[j-1]],0x8D7169 if j>2 else 0xDDC199,flip=side>0)
            add([socket[j-1],socket[j],p(.441,.128,1.527)],0x180F22,flip=side>0)
        add([p(.451,.067,1.536),p(.445,.163,1.563),p(.452,.129,1.508)],0xFF4C18,.54,flip=side>0)
        add([rim[0],rim[1],p(.343,.101,1.694),p(.403,0,1.638)],0xF3E1B8,flip=side<0)
        add([rim[2],rim[1],p(.343,.101,1.694)],0xC6A77E,flip=side>0)
    add([(.433,0,1.51),(.425,-.033,1.422),(.425,.033,1.422)],night)

def build():
    rows=[]
    for name in ['CacheWood','CacheLeaf','CacheTide','CacheNight','CacheSun','Regent','RegentLeft','RegentRight','FlightAxe','FlightQuarrel','HollowEyes']:
        i=['CacheWood','CacheLeaf','CacheTide','CacheNight','CacheSun','Regent','RegentLeft','RegentRight','FlightAxe','FlightQuarrel','HollowEyes'].index(name)
        faces.clear()
        if i<5:base.model(['commun','inhabituel','rare','epique','legendaire'][i])
        elif i==5:king()
        elif i<=7:arm(-1 if i==6 else 1)
        elif i==8:throwing_axe()
        elif i==9:quarrel()
        else:ossuary()
        rows.append('mesh '+name)
        for a,b,c,col,g in faces:
            rows.append(' '.join(f'{n:.5f}' for n in a+b+c)+' '+' '.join(map(str,rgb(col)))+f' {g}')
        print(name,len(faces))
    return rows
if __name__=='__main__':
    dest=ROOT/'Art/Vault.txt'
    head=dest.read_text().split('mesh CacheWood')[0].rstrip()
    dest.write_text(head+'\n'+'\n'.join(build())+'\n',encoding='ascii')
