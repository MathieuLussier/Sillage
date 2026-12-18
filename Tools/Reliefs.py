"""Cut class devices into the actual cape folds, and dress the standing meshes.
Units are metres, X forward. No Blender dependency. Re-run after Forge.py.
"""
from math import cos,sin,pi,tau,sqrt,isfinite
from pathlib import Path
from random import Random
from collections import Counter

art=Path(__file__).resolve().parents[1]/'Art'
fleet={b.splitlines()[0]:b.splitlines()[1:] for b in (art/'Fleet.txt').read_text('ascii').split('mesh ')[1:]}
out=[]
counts=Counter()
gold,brass,pearl,steel,iron,ink=0xf3b854,0x9d5329,0xffefb4,0xacc9ee,0x405370,0x211d34
blood,fire,ice,ghost,leaf,violet=0xc22443,0xff681f,0x69ebff,0x56ffcf,0x83c363,0xe792ff
aura=(ice,fire,0xc2f769,violet,0xffab24,0xff4135,0xd6fffe,0xbd8bff,ghost)
sides=(-1,1)
def add(p,q):return tuple(a+b for a,b in zip(p,q))
def mul(p,t):return tuple(a*t for a in p)
def vec(p,q):return add(q,mul(p,-1))
def lerp(p,q,k):return add(p,mul(vec(p,q),k))
def dot(p,q):return sum(a*b for a,b in zip(p,q))
def unit(p):return mul(p,1/sqrt(dot(p,p)))
def cross(p,q):
    x,y,z=p;a,b,c=q
    return (y*c-z*b,z*a-x*c,x*b-y*a)
def start(name,factors=(1,1,1)):
    global part,scale
    assert name not in counts and (name in fleet or name.startswith('Fen'))
    out.append('mesh '+name)
    part,scale=name,factors
def face(c,a,b,d,g=0):
    values=[tuple(round(z*k,5) for z,k in zip(p,scale)) for p in (a,b,d)]
    n=cross(vec(values[0],values[1]),vec(values[0],values[2]))
    if dot(n,n)<1.e-13:return
    assert all(isfinite(v) and abs(v)<5.5 for p in values for v in p)
    if part.startswith("foe"):
        assert all(x*x+y*y<=1 for x,y,z in values),part
    out.append(' '.join(f'{v:.5f}' for p in values for v in p)+f' {c>>16} {c>>8&255} {c&255} {g}')
    counts[part]+=1
def facet(poly,apex,colors,g=0):
    for i,p in enumerate(poly):face(colors[i%len(colors)],poly[i-1],p,apex,g)
def rim(o,u,v,n):
    return [add(o,add(mul(u,cos(i*tau/n)),mul(v,sin(i*tau/n)))) for i in range(n)]
def lance(a,b,r,c,t=0,g=0,n=5):
    axis=unit(vec(a,b))
    u=unit(cross(axis,(1,0,0) if abs(axis[0])<.75 else (0,1,0)))
    v=cross(axis,u)
    A=rim(a,mul(u,r),mul(v,r),n)
    if not t:facet(A,b,(c,),g);return
    B=rim(b,mul(u,t),mul(v,t),n)
    for j in range(n):
        face(c,A[j-1],A[j],B[j],g)
        face(c,A[j-1],B[j],B[j-1],g)
def stone(o,r,c,g=0,n=5):
    x,y,z=r
    row=rim(o,(x,0,0),(0,y,0),n)
    facet(row,add(o,(0,0,z)),(c,),g)
    facet(row[::-1],add(o,(0,0,-z)),(c,),g)
def leafblade(a,b,w,c,f=0.22,g=0):
    # Two intersecting creases on a tapered, convex lozenge.
    p=lerp(a,b,.39)
    ridge=mul(unit(cross(vec(a,b),w)),sqrt(dot(w,w))*f)
    row=[a,add(p,w),b,add(p,mul(w,-1))]
    facet(row,add(p,ridge),c,g)
    facet(row[::-1],add(p,mul(ridge,-1)),c,g)

# Each fold in Forge.cape has a different depth. Clip the heraldry in
# garment coordinates first, then use barycentric weights on that triangle.
def device(k):
    cloth=fleet['body'+str(k)]
    assert len(cloth)>156
    def stamp(polygon,c):
        for row in range(4):
            for col in range(1,11):
                for j in range(2):
                    tri=cloth[row*26+col*2+j]
                    pts=[tuple(map(float,tri.split()[i:i+3])) for i in (0,3,6)]
                    if k==1:pts=[(x,y/1.12,z/.82) for x,y,z in pts]
                    current=[(u+6-col,v-row) for u,v in polygon]
                    for key in (lambda a:a[0],lambda a:1-a[0],lambda a:a[1],lambda a:1-a[1],
                                lambda a:(a[1]-a[0]) if j else (a[0]-a[1])):
                        clipped=[]
                        for ix,b in enumerate(current):
                            a=current[ix-1]
                            s,t=key(a),key(b)
                            if (s<0)!=(t<0):clipped.append(lerp(a,b,s/(s-t)))
                            if t>=0:clipped.append(b)
                        current=clipped
                        if not current:break
                    mapped=[]
                    for u,v in current:
                        w=(1-v,u,v-u) if j else (1-u,u-v,v)
                        mapped.append(tuple(dot(axis,w)+bias for axis,bias in zip(zip(*pts),(-.009,0,.002))))
                    for i in range(2,len(mapped)):face(c,mapped[0],mapped[i-1],mapped[i],.27)
    # Different silhouettes per order, still identifiable on a monochrome cape.
    accent=aura[k]
    if k in (0,4):stamp([(0,1.14),(1,2.22),(0,3.82),(-1,2.22)],pearl if not k else blood)
    if k==1:stamp([(-2,1.5),(2,1.5),(1.28,2.14),(-1.28,2.14)],gold)
    if k==3:stamp([(0,1.2),(1,2.39),(0,3.6),(-1,2.39)],accent)
    for d in sides:
        def wing(points,c):stamp([(x*d,y) for x,y in points],c)
        if k in (0,4):
            wing([(.76,2.1),(4.58,1.39),(3.14,2.26),(1.16,2.67)],gold)
            wing([(1.25,2.8),(3.28,2.42),(2.32,3.08)],pearl if not k else blood)
        if k==1:
            wing([(.24,2.33),(1.09,2.33),(4.04,1.61),(3.63,2.42),(.13,3.65)],accent)
        if k==2:
            for h in (0,.77):wing([(0,1.19+h),(4.46,2.55+h),(.82,2.32+h),(0,1.92+h)],pearl if not h else leaf)
        if k==3:
            wing([(1.4,2.39),(3.23,1.49),(4.49,2.39),(3.23,3.34)],gold)
        if k==5:
            wing([(0,1.7),(4.68,3.5),(1.39,3.04),(0,2.31)],gold)
            wing([(.24,2.98),(4.02,1.2),(3.5,2.15),(.24,3.69)],fire)
        if k==6:
            wing([(0,3.77),(0,1.2),(.93,2.38),(.51,3.07)],pearl)
            wing([(.68,3.5),(2.71,1.51),(4.33,1.34),(3.61,2.6)],ice)
        if k==7:
            wing([(0,3.49),(0,2.87),(3.72,2.05),(4.02,2.69)],accent)
            wing([(2.91,2.31),(3.63,1.14),(4.02,2.69)],pearl)
        if k==8:
            wing([(.27,1.26),(2.96,1.56),(4.19,2.25),(.27,1.97)],pearl)
            wing([(.27,2.38),(3.94,2.5),(2.95,3.2),(.27,3.5)],ghost)
            wing([(1.25,3.24),(2.62,3.03),(1.51,3.8)],pearl)

for k in range(9):
    accent=aura[k]
    scaleHero=(1,1.12,.82) if k==1 else (1,1,1)
    start(f'body{k}',scaleHero)
    device(k)
    for d in sides:
        # Left and right pieces have different bases on the helm and on the mantle.
        if k==0:
            for n in range(3):
                leafblade((-.01,.206*d,1.73+n*.046),(-.52+n*.14,(.56-n*.07)*d,1.85+n*.19),
                          (.067,.071*d,.106),(gold,pearl,steel,gold),.6,.26)
        if k==1:
            lance((-.032,.38*d,1.96),(-.05,.456*d,2.004),.126,gold,.114)
            for j in range(3):
                leafblade((.006,.054*d,2.057),(-.34+j*.21,.094*d,2.38-j*.034),
                          (.105,0,.024),(brass,fire,gold))
        if k==2:
            for j in range(2):
                leafblade((-.06,.126*d,1.927),(-.59-.11*j,(.29+.18*j)*d,2.39-.27*j),
                          (.08,.113*d,.065),(accent,leaf,0x30966f),.67,.2)
            lance((-.12,.2*d,1.74),(-.58,.343*d,1.61),.058,brass)
        if k==3:
            points=[(cos(a)*.498,d*sin(a)*.45,1.848-.105*cos(a)) for a in [j*pi/7 for j in range(8)]]
            if d<0:points.reverse()
            facet(points,(0,0,2.114),(0x562777,0x9a4aad))
            for a,b in zip(points,points[1:]):lance(a,b,.027,gold,.027,n=4)
        if k==4:
            for n in range(3):
                leafblade((-.09,.19*d,1.79),(-.45-.12*n,(.77-.13*n)*d,1.97+.19*n),
                          (.021,.087*d,-.093),(gold,pearl,0xfffcde),.51,.2)
        if k==5:
            # Braided iron rings and a hackle of flame coloured wolf hair.
            for j in range(3):
                leafblade((-.065,.15*d,1.67-j*.081),(-.68-.065*j,(.18+.123*j)*d,1.89-.136*j),
                          (.095,.122*d,.041),(0x8c1d2e,0xec5a25,0xcd251a),.61,.22)
            lance((-.163,.413*d,2.035),(-.14,.48*d,2.137),.121,brass,.104)
        if k==6:
            leafblade((.09,.21*d,1.8),(-.12,.406*d,2.32),(.101,0,.08),(steel,ice,0xe1faff),g=.45)
            leafblade((0,.2*d,1.61),(.13,.574*d,1.99),(.051,.092*d,-.103),(ice,0x2a92ff,pearl))
        if k==7:
            for n in range(2):
                leafblade((-.063,.27*d,1.66),(-.826+.093*n,(.74-.33*n)*d,1.49+.28*n),
                          (.067,.132*d,-.071),(0x692b72,0xb05abe,0x554069),.59,.22)
            lance((-.117,.259*d,1.855),(-.237,.55*d,2.167),.071,violet)
        if k==8:
            a=(-.15,.21*d,1.989);b=(-.397,.536*d,2.223)
            lance(a,b,.082,0xdfcfa4,.062)
            for n in range(3):
                anchor=lerp(a,b,.46+.254*n)
                lance(anchor,add(anchor,(-.07,.11*d,.18+.087*n)),.056,ghost)
    # Distinct cast relic on the right hand.
    start(f'sword{k}',scaleHero)
    for d in ((1,-1) if k==5 else (1,)):
        if d<0:start('guard5')
        hand=(.357,.493*d,1.014)
        shaft=lambda v,l:add(hand,mul(unit(v),l))
        if k==0:
            axis=unit((.816,.156,.557))
            across=unit(cross(cross(axis,(-.42,.789,.342)),axis))
            for s in sides:
                base=add(shaft(axis,.18),mul(across,.21*s))
                leafblade(base,add(shaft(axis,.65),mul(across,.28*s)),mul(across,.098),(brass,gold,pearl))
                lance(base,add(shaft(axis,.57),mul(across,.29*s)),.028,ice,g=.61)
        if k in (1,5):
            # Match the exact tilt of Gardiens.axe. The crescents meet
            # both cutting edges even on the off-hand berserker axe.
            direction=unit((.531,.416*d,.772))
            q=shaft(direction,.68)
            axis=cross((0,0,1),direction)
            def bladepoint(x,y,z):
                a=-.226
                v=(x*cos(a)-y*sin(a),x*sin(a)+y*cos(a),z)
                twist=cross(axis,v)
                return add(q,add(v,add(twist,mul(cross(axis,twist),1/(1+direction[2])))))
            for s in sides:
                edge=[bladepoint(x,s*y,z) for x,y,z in [(.015,.19,.084),(0,.418,.322),(.026,.492,.015),
                       (0,.432,-.199),(0,.192,-.446),(.005,.193,-.136)]]
                facet(edge,bladepoint(.106,.324*s,.031),(iron,steel,pearl,gold,brass))
                facet(edge[::-1],bladepoint(-.116,.324*s,.031),(brass,steel,gold,steel))
                for a,b in zip(edge[1:4],edge[2:5]):lance(a,b,.034,accent,.033,g=.51,n=4)
            stone(bladepoint(.139,0,.011),(.096,.115,.136),accent,.74)
        if k==2:
            tip=add(hand,(.083,.024,.679))
            leafblade(lerp(hand,tip,.41),tip,(.107,.057,0),(leaf,ice,gold))
        if k==3:
            q=shaft((.209,.171,1),.956)
            for j in range(6):
                a=j*tau/6
                o=add(q,(.26*cos(a),.26*sin(a),.188+.116*sin(a)))
                lance(add(q,(0,0,.224)),o,.026,gold,.024,n=4)
                leafblade(o,add(o,(.09*cos(a),.09*sin(a),.175)),(.068*sin(a),-.068*cos(a),0),(violet,gold,pearl),g=.38)
        if k==4:
            q=shaft((.541,.168,.827),.746)
            for s in sides:
                leafblade(q,add(q,(-.03,s*.543,-.103)),(.106,.026,.111),(gold,pearl,fire))
                stone(add(q,(.25,.099*s,.216)),(.087,.066,.154),fire,1)
        if k==6:
            q=shaft((.44,.39,.91),.88)
            for s in (-1,0,1):
                a=add(q,(0,s*.164,.098))
                leafblade(a,add(q,(.144,.339*s,.604-.11*abs(s))),(.085,-.033,.018),(ice,pearl,0x259ae7),g=.49)
        if k==7:
            q=shaft((.22,.56,.81),1.016)
            for n in range(3):
                o=add(q,(.19*n,0,.03-.034*n))
                leafblade(o,add(o,(-.142,.024,.322-.05*n)),(.107,0,.038),(violet,iron,0xca49fd),.7,.13)
            mid=add(q,(.567,0,-.149))
            tip=add(q,(.992,0,-.569))
            hook=add(q,(.555,.01,-.344))
            facet([q,mid,tip,hook],add(q,(.53,.108,-.198)),(iron,violet,pearl,0x9613df))
            lance(q,hook,.052,violet,.048,.58)
            lance(hook,tip,.049,violet,g=.62)
        if k==8:
            q=add(shaft((.32,.26,.914),.955),(0,0,.225))
            for s in sides:
                lance(add(q,(0,s*.165,-.08)),add(q,(-.13,s*.272,.257)),.07,pearl)
            stone(q,(.189,.182,.246),0xe0ca9c,0,7)
            for s in sides:stone(add(q,(.136,.076*s,.047)),(.075,.067,.087),ghost,1)
    if k==2:
        start('guard2')
        base=(.357,-.493,1.014)
        for d in sides:
            for j in range(3):
                z=d*(.24+.138*j)
                o=add(base,(.041+.092*d,-.125,z))
                leafblade(o,add(o,(.075,.179,.236*d)),(.122,.012,-.02),(leaf,gold,0x197d54))


# The soldiers share a weathered red/gold livery. Different head contours
# identify their roles even when their hands overlap a neighbour's body.
pox=0xc3ed53
measure=(1.17,1.092,1.59,1.32,1,1.12,1,1.4,1.45,1.134,1.4,1.45,1.176,1.24,1.32,.69,.82,1.02,1,1,.94)
for k,s in enumerate(measure):
    if k==19:continue
    start(f'foe{k}',(s,s,s))
    if k==0:
        lance((.123,0,1.588),(.123,0,1.664),.248,0x992b29,.211,n=9)
        for d in sides:
            leafblade((.047,.186,1.616),(-.518,.316+.093*d,1.562+.148*d),(.037,.06,.036),(blood,0x751f29,brass))
    if k in (1,5,9,15):
        for j in range(4):
            base=(.214-.108*j,0,1.75+(0 if k==1 else .086))
            leafblade(base,add(base,(-.145-.09*j,0,.44-.064*j)),(.131,.046,.05),
                      (gold,blood,0xff6324,brass) if k!=9 else (iron,blood,steel))
    if k in (2,9):
        p=(-.164,-.129,.79)
        q=(-.238,-.34,1.412)
        lance(p,q,.12,0x452531,.137)
        lance(q,add(q,(0,-.017,.05)),.15,brass,.15)
        for i in range(3):
            tip=add(q,(-.194+.083*i,-.063-.036*i,.436-.067*i))
            lance(q,tip,.021,brass,.013,n=4)
            leafblade(lerp(q,tip,.515),tip,(.017,.057,0),(gold,pearl,blood))
    if k in (3,6,10):
        for d in sides:
            root={3:(-.123,.211*d,1.299),6:(-.123,.073*d,.577),10:(-.264,.164*d,1.678)}[k]
            o=add(root,(-.064,.097*d,.155 if d==1 else .087))
            size=.113 if k!=6 else .078
            lance(root,o,.045,brass,.048)
            stone(o,(size,size,size*.61),pox,.17,n=7)
            stone(add(o,(.031,.027,.029)),(.04,.04,.047),pearl,.22)
    if k==4:
        for j in range(4):
            leafblade((.313-j*.159,0,.749),(-.033-j*.196,0,1.098-.075*j),
                      (.021,.113,0),(0x6b223e,0xe34124,0xff7845))
    if k==7:
        for n in range(3):
            leafblade((.038,-.21,1.824),(-.26-.141*n,-.37,2.246-.13*n),(.041,.034,.053),(gold,blood,brass))
    if k==11:
        for j in range(8):
            a=j*tau/8;p=(.575*cos(a),.58*sin(a),1.812)
            stone(p,(.058,.058,.094),violet,.3)
    for d in sides:
        if k in (5,8,12):
            p=(0,.188*d,1.753)
            q=(-.26,.462*d,1.879)
            lance(p,q,.091,brass,.074)
            lance(q,add(q,(-.154,.052*d,.245)),.075,gold)
            stone(q,(.074,.116,.095),blood,.25)
        if k in (13,14,17):
            for j in range(3):
                a=(-.048,.173*d,1.501-.094*j)
                spread=min(1.,1.11/s)
                b=((-.68-.074*j)*spread,(.562-.122*j)*d*spread,1.97-.16*j)
                c=(violet,steel,ghost) if k!=13 else (fire,brass,gold)
                leafblade(a,b,(.035,.112*d,-.018),c,.28,.17)
        if k==16:
            p=(-.07,.54*d,1.86)
            q=(-.305,.66*d,2.43)
            lance(p,q,.18,0x575666,.146,n=4)
            lance(q,add(q,(0,0,.142)),.148,brass,n=4)
            leafblade(add(p,(.188,0,.04)),add(q,(.145,0,0)),(.01,.064,0),(gold,fire),.26,.73)
            for j in range(3):
                stone(add(p,(.192-.158*j,.162*d,.079)),(.179,.157,.101),0x688638)
        if k==18:
            a=(.329,.201*d,.763)
            for i in range(3):
                b=(.354-.18*i,(.39+.078*i)*d,.948-.067*i)
                leafblade(a,b,(.074,0,.074),(blood,gold,0xc44028))
        if k==20:
            # Processional vanes rising from the mantle, pointed like a reliquary.
            a=(-.161,.273*d,1.336)
            for j in range(3):
                b=(-.493-.072*j,(.84-.109*j)*d,1.569+.343*j)
                leafblade(a,b,(.01,.115*d,-.09),(0x5c357f,brass,0xb174c3,gold))
                lance(a,b,.026,gold,.013)
                stone(lerp(a,b,.79),(.057,.062,.101),ghost,.62)
            stone((.243,.425*d,1.448),(.102,.172,.132),gold)
            stone((.323,.425*d,1.467),(.07,.086,.087),violet,.44)
            lance((.269,.376*d,1.323),(.34,0,1.057),.022,gold,.021)
    if k==20:
        stone((.357,0,1.045),(.09,.119,.174),ghost,.66)

# Water-edge silhouettes. Each mesh can be placed and swayed as one unit.
rnd=Random(19136)
start('FenStalk')
for i in range(7):
    root=(rnd.uniform(-.256,.256),rnd.uniform(-.19,.19),-.088)
    a=i*tau/7
    dx,dy=cos(a),sin(a)
    length=rnd.uniform(.56,1.12)
    tip=add(root,(.157*dx,.157*dy,length))
    if i%2:
        stem=lerp(root,tip,.79)
        lance(root,stem,.021,0x759348,.018,n=4)
        lance(stem,tip,.047,0xb75921,.038,n=5)
        lance(tip,add(tip,(.013*dx,.013*dy,.061)),.039,gold)
    for f in sides:
        top=add(root,(.327*dx+f*.089,.327*dy,length*(.72+.151*f)))
        leafblade(root,top,(-.069*dy,.069*dx,0),(0x48796a,0xccbd5c,0x86b05f))
start('FenMoth')
# Single wing, pivot on the thorax. Two lobes with ochre eyespots.
for fore in (1,-1):
    a=(0,0,0)
    b=(.209*fore,.267,.035)
    c=(.015*fore,.232,-.013)
    o=(.083*fore,.163,.023)
    facet([a,(.117*fore,.079,.012),b,c],o,(0x753438,0xffcb60,0x914955,0xe58926),.32)
    stone(o,(.049,.055,.009),pearl,.66,n=5)
    stone(add(o,(0,0,.007)),(.023,.024,.007),0x692432)
lance((-.079,0,0),(.083,0,0),.018,brass)
start('FenBell')
# Marsh pilots' crooked lights, with iron straps and a five-sided honey glass.
wood=0x614033
joints=[(0,0,-.247),(-.088,0,.594),(-.132,0,1.314),(.013,0,1.92),(.531,0,2.129)]
for i,(a,b) in enumerate(zip(joints,joints[1:])):
    lance(a,b,.124-i*.017,wood,.113-i*.017,n=7)
    end=lerp(a,b,.92)
    lance(lerp(a,b,.814),end,.143-i*.017,brass,.14-i*.017,n=7)
lance(joints[2],(-.472,.076,1.674),.067,wood)
lance((.382,0,2.063),(.382,0,1.668),.024,iron,.025)
lance((.372,0,1.694),(.372,0,1.537),.048,brass,.254,n=6)
lance((.372,0,1.537),(.372,0,1.26),.176,0xffaf4c,.127,.83,n=6)
lance((.372,0,1.26),(.372,0,1.164),.188,brass,.036,n=6)
stone((.372,0,1.124),(.037,.037,.113),gold,.2)
for j in range(6):
    a=j*tau/6
    def window(z,r):return (.372+r*cos(a),r*sin(a),z)
    lance(window(1.537,.186),window(1.243,.147),.021,iron,.017,n=4)
    stone(window(1.569,.208),(.039,.036,.062),gold)
for d in sides:
    strip=(-.08,.137*d,.526)
    lance((0,0,.158),(-.471,.12*d,-.156),.08,wood,.036)
    leafblade(strip,add(strip,(-.019,d*.064,-.437)),(.062,.021,0),(0xff9137,0x7e3341,blood))
start('FenReef')
for i in range(5):
    a=i*tau/5
    center=(.526*cos(a),.437*sin(a),.011*i)
    ring=[add(center,(.318*cos(a+t*.585),.267*sin(a+t*.585),.037+.013*(t%3))) for t in range(11)]
    for j in range(10):face((0x3a8173,0x468d75,0x68a772)[j%3],ring[j],ring[j+1],center)
    if i%3:continue
    for j in range(6):
        b=j*tau/6
        tip=add(center,(.185*cos(b),.19*sin(b),.21+.031*(j%2)))
        leafblade(center,tip,(-.079*sin(b),.079*cos(b),0),(0xd5ffee,0x7bddd0,0xffe7be),.24,.095)
    stone(add(center,(0,0,.168)),(.075,.075,.116),gold,.58,n=6)

assert all(counts[f'body{i}'] and counts[f'sword{i}'] for i in range(9))
assert all(0<n<512 for n in counts.values())
assert len(counts)==44,counts
dest=art/'Reliefs.txt'
dest.write_text('\n'.join(out)+'\n',encoding='ascii',newline='\n')
print(f'{len(counts)} meshes, {sum(counts.values())} faces, largest {counts.most_common(1)}')
