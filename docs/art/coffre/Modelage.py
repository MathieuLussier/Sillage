"""Études de géométrie indépendantes. Aucune écriture dans Art/ ou Content/."""
from pathlib import Path
from math import cos, sin, pi, sqrt
from collections import Counter
ROOT=Path(__file__).resolve().parents[3]
WORK=ROOT/"Local"/"Atelier94"
DEST=Path(__file__).resolve().parent
black=0x101320
iron=0x202234
edge=0x424557
brass=0xA25324
gold=0xE09835
light=0xFFCF68
high=0xFFE6A5
oak=0x47182A
bark=0x702734
blue=0x163142
teal=0x116062
jade=0x30A49B
faces=[]
def add(p,c,glow=0,flip=False):
    if flip:p=list(reversed(p))
    for j in range(1,len(p)-1):
        a,b,d=p[0],p[j],p[j+1]
        assert len(set((a,b,d)))==3
        faces.append((a,b,d,c,glow))
def loft(rings,c,tops=None,inv=False,cap=True):
    n=len(rings[0])
    if cap:add(rings[0],(c[0][0] if isinstance(c[0],list) else c[0]) if isinstance(c,list) else c,flip=not inv)
    for j,(a,b) in enumerate(zip(rings,rings[1:])):
        col=c[j] if isinstance(c,list) else c
        for i in range(n):
            k=(i+1)%n
            add([a[i],a[k],b[k],b[i]],col[i] if isinstance(col,list) else col,flip=inv)
    if cap:add(rings[-1],tops if tops else col[0] if isinstance(col,list) else col,flip=inv)
def rect(z,x,y,w,l,b=0):
    i,j=w*.5,l*.5
    if b:
        pts=((-i+b,-j),(i-b,-j),(i,-j+b),(i,j-b),(i-b,j),(-i+b,j),(-i,j-b),(-i,-j+b))
    else:pts=((-i,-j),(i,-j),(i,j),(-i,j))
    return [(x+a,y+d,z) for a,d in pts]
def block(x,y,z,w,l,h,c,b=0):
    loft([rect(k,x,y,w,l,b) for k in (z,z+h)],c)
def front(x,profile,depth,c,frame=None):
    # From -X, the points on the front face follow local y,z counterclockwise.
    rings=[[(a,y,z) for y,z in profile] for a in (x,x+depth)]
    loft(rings,c,frame or c)
def jewel(x,y,z,w,h,c=gold,central=black):
    add([(x,y-w,z),(x,y,z+h),(x,y+w,z),(x,y,z-h)],c)
    add([(x-.002,y-w*.48,z),(x-.002,y,z+h*.49),(x-.002,y+w*.48,z),(x-.002,y,z-h*.49)],central)
def lid(curve,lo,hi,paints,cap=iron):
    outline=[(curve[0][0],curve[0][1]-.025),(curve[-1][0],curve[-1][1]-.025)]+list(reversed(curve))
    # Triangulate only flat end caps. The top receives hand-chosen plank colours.
    for d in [lo,hi]:
        add([(x,d,z) for x,z in outline],cap,flip=d==hi)
    for j,((a,b),(c,d)) in enumerate(zip(curve,curve[1:])):
        add([(a,lo,b),(c,lo,d),(c,hi,d),(a,hi,b)],paints[j] if isinstance(paints,list) else paints)
    add([(curve[0][0],hi,curve[0][1]),(curve[-1][0],hi,curve[-1][1]),(curve[-1][0],lo,curve[-1][1]),(curve[0][0],lo,curve[0][1])],iron)
def footed(wood,w=.79,l=1.22,clip=.06):
    for side in (-1,1):
        block(0,side*(l/2-.12),0,w+.04,.19,.12,brass,.038)
    loft([rect(.07,0,0,w-.08,l-.04,clip),rect(.145,0,0,w,l,clip),rect(.5,0,0,w,l,clip)],
        [iron,wood],black)
    for z,clr,h in ((.125,brass,.046),(.47,iron,.07),(.53,gold,.038)):
        block(0,0,z,w+.05,l+.06,h,clr,clip)
def lock(x,w=.17,z=.48):
    # A tab wrapped around the lip. Its actual keyhole stays dark even unlit.
    for f,c,off in [(1,iron,0),(.77,gold,-.027)]:
        pts=[(-w*f,z+.145*f),(-w*f,z-.06*f),(0,z-.205*f),(w*f,z-.06*f),(w*f,z+.145*f)]
        front(x+off,pts,.052,c)
    jewel(x-.031,0,z+.005,w*.38,.089,high,black)
    front(x-.036,[(-.029,z-.077),(.029,z-.077),(.009,z),(-.009,z)],.006,black)
def topdiamond(x,y,z,w,l,c,peak=.018):
    d=[(x-w,y,z),(x,y-l,z),(x+w,y,z),(x,y+l,z)]
    for i in range(4):add([d[i],d[(i+1)%4],(x,y,z+peak)],c[i] if isinstance(c,list) else c)
def voute(fine=False,extra=True):
    footed(oak)
    curve=[(-.407,.55),(-.338,.687),(-.166,.787),(.083,.819),(.252,.761),(.39,.644),(.407,.55)]
    lid(curve,-.618,.618,[0x8F2F29,0xB44526,0x923024,0x7C2330,0x511C28,0x3f1421],oak)
    for d in [-1,1]:
        y=d*.502
        block(0,y,.085,.854,.136,.475,iron)
        block(-.437,y,.155,.034,.073,.328,gold)
        for w,c,h in [(.164,black,.024),(.087,gold,.042)]:
            lid([(x*(1+h),z+h) for x,z in curve],y-w/2,y+w/2,c,brass if c==gold else iron)
        if extra:
            for v in [.244,.43]:jewel(-.457,y,v,.026,.029,light,brass)
    lid([(x*1.025,z+.021) for x,z in curve],-.108,.108,black,iron)
    if extra:lid([(x*1.034,z+.037) for x,z in curve],-.035,.035,gold,brass)
    if fine:
        topdiamond(.01,0,.855,.16,.16,[gold,light,brass,gold],.04)
        topdiamond(.01,0,.89,.065,.064,black)
    lock(-.477,.182)
def nef(fine=False,extra=True):
    footed(blue,.78,1.07)
    # The two ends turn upwards like the bow of a ferry.
    def plank(x,y,z,tip):
        r=abs(y)
        return (x,y,z+tip*max(0,(r-.32)/.34))
    for s in [-1,1]:
        for j,(z,w,l,d,k,h) in enumerate([(.16,.39,.51,.32,.6,.43),(.42,.4,.558,.28,.615,.6),(.55,.405,.60,.215,.68,.863)]):
            def ring(y,width,b,t):
                return [(-width,s*y,b),(width,s*y,b),(width,s*y,t),(-width,s*y,t)]
            loft([ring(l,w,z-.02,z+.075),ring(k,d,h-.112,h)],iron if j==0 else brass if j==1 else gold,light if j==2 else iron,inv=s>0)
    xy=[(-.385,.548),(-.29,.638),(-.1,.701),(.16,.701),(.38,.548)]
    for u,v in zip([-.574,-.36,.36],[-.36,.36,.574]):
        for j,clr in enumerate([blue,teal,0x227777,0x17444F]):
            x,z=xy[j];x1,z1=xy[j+1]
            add([plank(x,u,z,.13),plank(x1,u,z1,.13),plank(x1,v,z1,.13),plank(x,v,z,.13)],clr)
    for s in [-1,1]:
        for d in [-1,1]:
            wing=[(d*.42,s*.09,.546),(d*.414,s*.49,.53),(d*.355,s*.637,.807),(d*.39,s*.38,.656)]
            add(wing,light if d==-1 else brass,flip=s*d<0)
            if extra:add([(d*.42,s*.14,.45),(d*.42,s*.41,.475),(d*.42,s*.47,.365)],gold)
    topdiamond(.018,0,.714,.291,.31,[gold,light,brass,gold],.084)
    topdiamond(.018,0,.778,.175,.169,[blue,iron,blue,black],.062)
    if extra:topdiamond(.018,0,.831,.048,.05,high,.025)
    lock(-.455,.16)
def stele(fine=False,extra=True):
    # Chamfered stone and lapis sarcophagus with a broad sun clasp.
    for d in [-1,1]:block(0,d*.405,0,.716,.23,.137,iron,.043)
    def shell(z,w,l,b):return rect(z,0,0,w,l,b)
    loft([shell(.075,.77,1.13,.14),shell(.157,.88,1.264,.154),shell(.236,.777,1.18,.146),shell(.47,.81,1.246,.15)],[brass,iron,0x314061],black)
    block(0,0,.47,.856,1.31,.075,black,.15)
    block(0,0,.533,.907,1.386,.055,gold,.145)
    loft([shell(.587,.901,1.38,.151),shell(.72,.727,1.22,.165),shell(.756,.667,1.16,.187)],
        [[0x9C8069,0xCAC3A5,0xB6AB99,0xFFE1B3,0xBE9F73,0xF6DDAB,0xD9CAA7,0xFCDEAB],brass],0x15213D)
    for d in [-1,1]:
        for side in [-1,1]:
            block(d*.302,side*.454,.148,.129,.119,.38,brass,.024)
        if extra:topdiamond(0,d*.434,.76,.057,.083,light)
    for z,w,c in [(.757,.32,gold),(.778,.243,black),(.799,.181,0x42668A)]:
        topdiamond(0,0,z,w,w*1.03,c,.03)
    if extra:
        topdiamond(0,0,.827,.069,.068,high,.054)
    lock(-.493,.152,.46)
def origin():
    txt=(ROOT/'Art/Vault.txt').read_text().split('mesh Coffer\n')[1].split('mesh ')[0]
    for row in txt.splitlines():
        p=list(map(float,row.split()))
        if p:faces.append((tuple(p[:3]),tuple(p[3:6]),tuple(p[6:9]),int(p[9])*65536+int(p[10])*256+int(p[11]),p[12]))
def rgb(k):return k>>16,k>>8&255,k&255
def model(name):
    faces.clear()
    if name=='origine':origin()
    elif name=='voute':voute()
    elif name=='nef':nef()
    elif name=='stele':stele()
    else:finish(name)
    return faces.copy()
def export(name):
    fs=model(name)
    p=[xyz for f in fs for xyz in f[:3]]
    for a,b,c,color,g in fs:
        u,v=[[q[i]-a[i] for i in range(3)] for q in [b,c]]
        assert sum((u[i]*v[i-1]-u[i-1]*v[i])**2 for i in range(3))>1e-13
    bounds=[[round(f(x[i] for x in p),4) for f in (min,max)] for i in range(3)]
    fmt=lambda t:' '.join(f'{k:.5f}' for k in t)
    (WORK/(name+'.txt')).write_text('mesh Coffer\n'+''.join(f'{fmt(a+b+c)} {fmt(rgb(k))} {glow}\n' for a,b,c,k,glow in fs))
    print(name,len(fs),bounds)


def case(hull,rail):
    for s in (-1,1):
        block(0,s*.494,0,.78,.167,.13,iron)
        block(-.352,s*.494,.018,.101,.155,.05,rail)
    corners=[rect(.076,0,0,.74,1.131,.078),rect(.143,0,0,.8,1.22,.09),
             rect(.18,0,0,.8,1.22,.09),rect(.438,0,0,.833,1.26,.092),rect(.52,0,0,.877,1.298,.082)]
    loft(corners,[iron,rail,hull,iron],black)
    for s in [-1,1]:
        # Strap below the lid, traced to its foot.
        x=-.429
        block(x,.495*s,.124,.046,.146,.364,black)
        block(x-.022,.495*s,.16,.032,.076,.298,rail)
        for z in [.204,.406]:jewel(x-.04,.495*s,z,.028,.031,light,brass)
def topplate(x0,z0,slope,sw,sz,grade):
    def p(u,v,offset=0):
        return (x0+v*sz,u*sw,z0+v*sz*slope+offset)
    # A raised escutcheon seen both in profile and in the high gameplay view.
    for fac,h,col in [(1,0,black),(.86,.018,grade),(.59,.029,iron)]:
        pts=[p(a*fac,b*fac,h) for a,b in [(0,-1.15),(-1,-.2),(-.9,.50),(0,.92),(.9,.5),(1,-.2)]]
        add(list(reversed(pts)),col)
    for k,dx in enumerate([-.99,.99]):
        add([p(0,-.96,.023),p(.83*dx,-.18,.023),p(.6*dx,-.21,.024)],light if k else brass)
    def dot(a,b,off=0):return p(a,b,.047+off)
    pin=[dot(0,-.235),dot(.315,.065),dot(0,.386),dot(-.315,.065)]
    for i,clr in enumerate([gold,high,light,brass]):add([pin[i],pin[(i+1)%4],dot(0,.062,.028)],clr)
    add([dot(-.128,-.452),dot(.128,-.452),dot(0,-.12)],light)
def closeA(excess=False):
    case(0x581831,0xB86C2D)
    arc=[(-.425,.502),(-.379,.621),(-.29,.701),(-.153,.77),(.031,.797),(.221,.759),(.376,.632),(.425,.502)]
    lid(arc,-.62,.62,[0x6A1828,0xBB3825,0x912032,0xC23D25,0x931C2D,0x731929,oak],0x371329)
    # Two reinforced arches. Dark spacers separate metal from lacquer.
    for side in [-1,1]:
        y=side*.5
        for w,c,scale,lift in [(.178,black,1.03,.018),(.10,[brass,light,gold,light,gold,brass,brass],1.042,.039)]:
            lid([(x*scale,z+lift) for x,z in arc],y-w*.5,y+w*.5,c,iron)
        block(0,y,.446,.902,.166,.098,brass)
        block(-.452,y,.462,.025,.17,.04,light)
        # Raised edge to catch light when the chest is seen from the side.
        lid([(x*1.008,z+.006) for x,z in arc],side*.62-.025,side*.62+.025,brass,gold)
        if excess:
            for j in (0,1):
                q=side*(.243+j*.091)
                topdiamond(.029,q,.808,.084,.031,light)
    # Central lock wraps over the front. No particles or emission.
    block(0,0,.48,.89,1.184,.034,light)
    lid([(x*1.046,z+.014) for x,z in arc],-.078,.078,black,iron)
    front(-.489,[(-.173,.566),(-.15,.314),(0,.199),(.15,.314),(.173,.566)],.072,black)
    front(-.493,[(-.126,.536),(-.10,.34),(0,.251),(.10,.34),(.126,.536)],.01,brass)
    jewel(-.501,0,.416,.077,.107,light,iron)
    # The clasp has a metal backing, including the edges visible at eye level.
    plate=[(-.273+.212*b,.199*a,.749+.49*.212*b) for a,b in [(0,-1.15),(-1,-.2),(-.9,.50),(0,.92),(.9,.5),(1,-.2)]]
    for i,q in enumerate(plate):
        n=plate[(i+1)%6]
        add([q,n,(n[0]+.052,n[1],n[2]-.075),(q[0]+.052,q[1],q[2]-.075)],iron)
    topplate(-.273,.749,.49,.199,.212,gold)
def closeB(excess=False):
    case(0x132A37,0xAA622D)
    # Dark edge, strong teal fields and a scooped profile with two high ends.
    def rib(y,s):
        size=1-abs(y)*.3
        sec=[(-.419,.506),(-.37,.598),(-.129,.681),(.151,.692),(.376,.602),(.419,.506)]
        return [(x*size,y,z+s) for x,z in sec]
    rails=[(-.674,.174),(-.545,.094),(-.31,.008),(0,0),(.31,.008),(.545,.094),(.674,.174)]
    for j,((l,h),(r,t)) in enumerate(zip(rails,rails[1:])):
        a,b=rib(l,h),rib(r,t)
        palette=[0x142835,0x106465,0x11787A,0x18515B,0x142835]
        if j in (0,5):palette=[brass,gold,light,gold,brass]
        elif j in (1,4):palette=[iron,0x103F48,0x134D57,0x122838,iron]
        for k in range(5):
            add([a[k],a[k+1],b[k+1],b[k]],palette[k])
        for k in [0,5]:
            add([(a[k][0],l,.49),a[k],b[k],(b[k][0],r,.49)],iron)
        if j in [0,5]:add(a if j==0 else b,iron)
    for s in (-1,1):
        for f in (-1,1):
            # One folded ribbon follows the actual lip. No overlapping fins.
            def rail(y,x,z,u,v):
                return [(f*x,s*y,z),(f*(x+.023),s*y,u),(f*(x+.007),s*y,v)]
            ribs=[rail(.085,.432,.487,.510,.546),rail(.324,.429,.457,.532,.604),
                  rail(.56,.382,.508,.616,.692),rail(.674,.332,.603,.693,.761)]
            for i,(a,b) in enumerate(zip(ribs,ribs[1:])):
                for j,col in enumerate([brass,[gold,light,gold][i]]):
                    add([a[j],b[j],b[j+1],a[j+1]],col,flip=s*f<0)
                p,q=rib([.085,.324,.56][i]*s,[.002,.013,.103][i])[0 if f==-1 else -1],rib([.324,.56,.674][i]*s,[.013,.103,.174][i])[0 if f==-1 else -1]
                add([a[2],b[2],q,p],iron,flip=s*f<0)
                add([a[0],(p[0],p[1],.488),(q[0],q[1],.488),b[0]],iron,flip=s*f<0)
            add(ribs[-1],brass,flip=s*f>0)
            if excess:add([(f*.436,s*.189,.243),(f*.441,s*.464,.291),(f*.434,s*.431,.36)],gold,flip=s*f<0)
    # A darker recessed sweep around the central clasp, away from the gold signal.
    topdiamond(.037,0,.702,.28,.305,[iron,black,iron,black],.026)
    topdiamond(.037,0,.723,.233,.252,[gold,brass,light,gold],.039)
    topdiamond(.037,0,.759,.146,.164,[0x183343,0x152C3C,0x193945,0x14303C],.037)
    topdiamond(.037,0,.787,.088,.076,[0x156365,0x31B1A1,0x94EACC,0x48B69A],.062)
    lock(-.482,.18,.439)
def plain():
    # Shallow cedar box. Two iron hoops, a plain hasp and a worn steel lip.
    for s in (-1,1):
        block(0,s*.472,0,.765,.137,.122,iron)
    block(0,0,.07,.786,1.18,.386,0x673326,.046)
    block(0,0,.235,.791,1.186,.022,0x381F1D)
    block(0,0,.415,.81,1.212,.06,0x331D21,.042)
    for j,c in enumerate([0x9D512D,0xB96739,0x96512D,0xBC6B3C]):
        block(-.306+.204*j,0,.473,.20,1.208,.135,c)
    for s in (-1,1):
        block(0,s*.47,.056,.84,.118,.576,0x353441)
        block(0,s*.47,.613,.787,.070,.023,0x827676)
    block(-.434,0,.287,.118,.215,.298,iron)
    block(-.489,0,.33,.025,.133,.169,0xC0A387)
    block(-.503,0,.375,.013,.043,.075,black)
    block(-.268,0,.587,.32,.191,.031,iron)
    block(-.235,0,.613,.191,.111,.014,0xC6BDA8)
def verdure():
    # An angular pitched lid with a single branch worked into the ridge.
    for s in (-1,1):
        block(0,s*.438,0,.742,.17,.14,iron)
    loft([rect(.096,0,0,.707,1.06,.076),rect(.164,0,0,.796,1.18,.071),
         rect(.475,0,0,.823,1.224,.055)], [0xA36834,0x163C34],black)
    block(0,0,.417,.86,1.252,.048,brass,.062)
    curve=[(-.436,.497),(-.332,.587),(.02,.762),(.373,.581),(.436,.497)]
    lid(curve,-.616,.616,[0x134633,0x358254,0x195341,0x174738],0x122E33)
    for s in (-1,1):
        y=s*.468
        block(0,y,.107,.858,.105,.402,iron)
        lid([(x*1.022,z+.02) for x,z in curve],y-.06,y+.06,iron,iron)
        lid([(x*1.03,z+.036) for x,z in curve],y-.028,y+.028,0xB38549,brass)
    block(0,0,.749,.065,1.214,.036,0xCEA35B)
    lock(-.458,.133,.43)
    for s in (-1,1):
        def p(x,y,l):return (x,y*s,.776+x*.49+l)
        def part(seq,col):add([p(*v) for v in seq],col,flip=s==1)
        part([(-.366,0,.016),(-.285,.153,.004),(-.031,.304,.021),(-.133,.062,.036)],iron)
        part([(-.362,0,.02),(-.262,.106,.018),(-.083,.25,.03),(-.157,.048,.055)],0x88D584 if s<0 else 0x53B371)
        part([(-.362,0,.022),(-.083,.25,.032),(-.157,.048,.056)],0xC7F9A7 if s<0 else 0x6AC579)
def recolour(mapping):
    faces[:]=[(a,b,c,mapping.get(k,k),g) for a,b,c,k,g in faces]
def lapis():
    closeA()
    recolour({0x581831:0x172956,0x6A1828:0x123362,0xBB3825:0x246FBA,0x912032:0x2250AC,0xC23D25:0x2A84CE,0x931C2D:0x204480,0x731929:0x1C2D60,oak:0x182644,0x371329:0x152853})
def amethyst():
    closeB()
    recolour({0x132A37:0x291839,0x142835:0x2E1947,0x106465:0x752E9C,0x11787A:0x9232CA,0x18515B:0x563067,0x103F48:0x542064,0x134D57:0x652183,0x122838:0x3E1A66,0x156365:0x6F23D2,0x31B1A1:0xB748F9,0x94EACC:0xF2C4FF,0x48B69A:0xD488FF})
def crown():
    # A reliquary with a cut-away crown and two solid, stepped wings.
    for s in (-1,1):
        block(0,s*.438,0,.728,.211,.139,brass,.038)
        block(-.357,s*.438,.05,.04,.163,.086,gold)
    loft([rect(.088,0,0,.777,1.165,.099),rect(.187,0,0,.88,1.248,.082),rect(.442,0,0,.875,1.264,.083),rect(.51,0,0,.936,1.302,.105)],
         [iron,0x611E26,brass],iron)
    loft([rect(.508,0,0,.937,1.31,.096),rect(.606,0,0,.951,1.338,.116),
          rect(.725,0,0,.731,1.144,.125)],[iron,[gold,light,brass,gold,light,gold,brass,light]],0x431D37)
    for s in [-1,1]:
        block(-.443,s*.442,.128,.053,.144,.344,iron)
        block(-.471,s*.442,.144,.024,.08,.312,gold)
        for i,(x,y,w,z,h) in enumerate([(.16,.366,.181,.685,.322),(-.034,.352,.155,.667,.245),(-.218,.325,.129,.636,.186)]):
            rings=[rect(z,x,y*s,w,.236),
                   rect(z+.097,x,(y+.082)*s,w,.272),
                   rect(z+h,x+.117,(.676-i*.038)*s,.038,.053)]
            loft(rings,[brass,[gold,light,high,gold] if i!=1 else [brass,gold,light,brass]],high)
    lock(-.524,.196,.472)
    topdiamond(-.026,0,.735,.439,.326,black,.074)
    topdiamond(-.026,0,.763,.384,.284,[gold,brass,light,gold],.098)
    topdiamond(-.026,0,.832,.315,.233,0x8C391D,.09)
    topdiamond(-.026,0,.872,.234,.166,[0xED5D1E,0xFFA02A,0xFFF5AF,0xFFD34D],.201)
    topdiamond(-.026,0,1.002,.097,.062,0xFFF7D2,.08)
    # The prongs originate on the rear edge above the black saddle.
    for side in [-1,0,1]:
        height=1.153 if not side else 1.05
        mid=side*.24
        loft([rect(.68,.294,mid,.138,.145),rect(.897,.31,mid,.086,.188),
              rect(height,.39,mid*1.22,.039,.027)],[brass,[light,gold,light,gold]],high)

def finish(name):
    levels={'commun':plain,'inhabituel':verdure,'rare':lapis,'epique':amethyst,'legendaire':crown}
    if name in levels:return levels[name]()
    if name.startswith('A'):closeA(name.endswith('plus'))
    elif name.startswith('B'):closeB(name.endswith('plus'))
    else:raise KeyError(name)

if __name__=='__main__':
    import sys
    WORK.mkdir(exist_ok=True,parents=True)
    for name in sys.argv[1:] or ['origine','voute','nef','stele','A','Aplus','B','Bplus','commun','inhabituel','rare','epique','legendaire']:export(name)
