"""Ordre de l'Abbaye. Entrée via Forge.py."""

def hood(c=leaf,trim=gold,face=True):
    # Deux pans descendant sur le col
    section((-.033,0,1.738),(.265,.267),[(-.281,0,None),(-.236,1.083,tint(c,.732)),(.013,1.065,mix(c)),(.225,.841,c),(.321,.39,mix(c)),(.343,0,c)],9)
    oval((.159,0,1.722),(.111,.229,.251),ink)
    if face:
        oval((.196,0,1.704),(.094,.161,.192),skin,10)
        gem((.282,0,1.685),(.031,.044,.048),flush,5)
        box((.275,0,1.634),(.013,.073,.012),scarlet)
    for d in (-1,1):
        panel([(.135,.237*d,1.452),(.249,.192*d,1.635),(.221,.179*d,1.853),(.306,0,1.943),(.111,.03*d,2.028),(.034,.216*d,1.878),(.022,.274*d,1.612)],(.211,.254*d,1.749),mix(c))
        rod((.309,0,1.944),(.229,.183*d,1.851),.018,trim,5)
        rod((.229,.183*d,1.851),(.256,.187*d,1.642),.016,trim,5)
        if face:
            gem((.277,.074*d,1.732),(.016,.036,.037),dark,6)
            gem((.288,.068*d,1.733),(.011,.017,.026),leaf,6)
            gem((.296,.065*d,1.742),(.006,.008,.009),white,5)
            rod((.283,.029*d,1.766),(.26,.124*d,1.797),.012,oak,5)
            spike([(.147,.169*d,1.846,.044),(.207,.163*d,1.612,.051),(.161,.216*d,1.427,.045),(.254,.187*d,1.222,0)],[brass,gold,brass])
        else:
            box((.264,.086*d,1.733),(.022,.074,.026),rune,.22*d)
    gem((.301,0,1.963),(.031,.047,.071),trim,6)

def pole(p,dir,r=.039,length=.991,c=oak):
    u=V(dir).normalized()
    p=V(p)
    rod(p-u*length,p+u*length,r,c,8)
    for t in (-.932,-.48,-.114,.126,.516,.942):
        rod(p+u*(t-.024)*length,p+u*(t+.024)*length,r*1.24,gold,8)
    return p+u*length

def axe(p,d=1):
    u=V((.531,.416*d,.772)).normalized()
    q=pole(p,u,.055,.68,brown)
    a=len(M.tri)
    for d in (-1,1):
        panel([(.009,.051*d,.132),(.004,.207*d,.141),(.0,.36*d,.237),(.026,.432*d,.018),(.0,.396*d,-.168),(.0,.236*d,-.384),(.0,.199*d,-.122),(.012,.043*d,-.096)],(.113,.233*d,.031),[silver,edge,silver,edge,steel,mail,steel],.168)
        rod((.113,.09*d,.019),(.129,.247*d,-.056),.019,gold,5)
        gem((.101,.225*d,.005),(.039,.067,.081),fire,6)
    oval((0,0,0),(.141,.134,.153),brass,7)
    gem((0,0,.192),(.121,.117,.149),edge,6)
    turn(a,(0,0,0),V((0,0,1)).rotation_difference(u).to_matrix()@Matrix.Rotation(-.226*d,3,'Z'))
    for j in range(a,len(M.tri)):
        x,y,z,c=M.tri[j]
        M.tri[j]=(x+q,y+q,z+q,c)

def dwarf(part):
    if part in ('left','right'):leg(-1 if part=='left' else 1,brass,leather,gold)
    elif part in ('guard','sword'):
        d=1 if part=='sword' else -1
        p=arm(d,brass,gold)
        for j in range(3):
            rod((.139-j*.129,.432*d,1.509),(.206-j*.18,.558*d,1.708),.067,steel,5,0)
        if d==1:axe(p)
        else:
            for k in (-1,1):
                oval(p+V((.073,.074*k,.0)),(.134,.097,.171),brass,6)
                gem(p+V((.209,.066*k,.001)),(.107,.051,.079),gold,5)
    else:
        cape(brown,gold,.725,1.04)
        harness(brass,wine,gold)
        oval((.073,0,1.729),(.266,.277,.321),skin,9)
        oval((.144,0,1.497),(.264,.29,.307),beard,10)
        section((-.011,0,1.824),(.329,.319),[(-.019,0,None),(-.013,1,boot),(.072,1,gold),(.182,.9,steel),(.285,.573,mail),(.304,0,steel)])
        for d in (-1,1):
            spike([(0,.261*d,1.934,.106),(-.071,.428*d,1.964,.1),(-.041,.529*d,2.114,.061),(.075,.558*d,2.316,0)],[brass,bone,white],7)
            gem((.324,.111*d,1.74),(.026,.043,.052),dark,6)
            gem((.349,.11*d,1.742),(.015,.017,.018),white,5)
            rod((.356,.038*d,1.788),(.302,.182*d,1.827),.039,beard,5)
            for j in range(5):
                oval((.308,.187*d-.026*d*(j%2),1.56-.109*j),(.087,.079,.124),tint(beard,.97+j*.07),6)
            ring((.302,.177*d,1.167),.078,.025,gold,8)
            spike([(.354,.018*d,1.602,.072),(.411,.126*d,1.579,.089),(.336,.237*d,1.648,.046),(.301,.254*d,1.713,0)],brass)
        spike([(.306,0,1.49,.139),(.346,0,1.248,.127),(.277,0,.953,0)],[beard,tint(beard,1.22)],7)
        gem((.352,0,1.676),(.069,.101,.089),flush,6)
        gem((.312,0,1.929),(.05,.089,.131),gold,6)
        gem((.347,0,1.928),(.034,.053,.08),fire,6)

def bow(p):
    p=V(p)
    first=len(M.tri)
    tips=[]
    for d in (-1,1):
        prev=p
        for j,(x,y,z,r) in enumerate([(-.034,-.072,.213,.047),(-.126,-.147,.424,.054),(-.317,-.225,.667,.032),(-.369,-.271,.783,.014),(-.359,-.289,.851,0)]):
            q=p+V((x,y*d,z*d))
            rod(prev,q,.046 if j<3 else .031,[gold,oak,leather,gold,brass][j],6,r)
            if j==3:tips.append(q)
            if j<3:gem(q,(.065,.078,.067),gold,6)
            prev=q
    rod(*tips,.012,white,5)
    turn(first,p,Matrix.Rotation(1.362,3,'Z')@Matrix.Rotation(.224,3,'Y'))
def ranger(part):
    if part in ('left','right'):leg(-1 if part=='left' else 1,leather,leaf,brass)
    elif part=='body':
        cape(leaf,thistle,1.033)
        harness(leather,leaf,gold)
        hood(leaf,thistle)
        rod((-.235,.164,.85),(-.196,-.304,1.529),.131,oak,8,.133)
        for j in range(4):
            a=V((-.213-.051*(j%2),-.271-.041*j,1.411))
            b=a+V((-.091,-.224,.439+.049*(j%3)))
            rod(a,b,.014,brass,5)
            gem(b,(.032,.051,.114),bone,5)
    elif part=='sword':
        p=arm(1,leaf,brass)
        rod(p-V((.043,.007,.343)),p+V((.062,.018,.526)),.021,brass,6)
        rod(p+V((.062,.018,.526)),p+V((.083,.024,.679)),.061,cyan,4,0)
        gem(p-V((.041,.007,.28)),(.047,.032,.109),bone,5)
    elif part=='guard':bow(arm(-1,leaf,brass))

def mage(part):
    if part in ('left','right'):leg(-1 if part=='left' else 1,shade,amethyst,brass)
    elif part=='body':
        cape(amethyst,gold,1.067,1.099)
        harness(amethyst,plum,gold)
        section((0,0,.994),(.284,.336),[(-.469,0,None),(-.439,1.13,plum),(-.401,1.091,gold),(-.058,.801,amethyst),(-.04,0,gold)])
        hood(amethyst,gold,False)
        spike([(-.073,0,1.941,.206),(-.093,0,2.117,.16),(-.202,.027,2.244,.107),(-.454,.083,2.307,0)],amethyst,8)
        ring((-.062,0,2.108),.148,.02,gold,9)
        gem((-.457,.083,2.258),(.055,.056,.083),rune,6)
    elif part=='sword':
        p=arm(1,amethyst,gold)
        q=pole(p,(.209,.171,1),.037,.956,plum)
        for d in (-1,1):
            spike([(*q,.039),(*(q+V((0,.141*d,.147))),.044),(*(q+V((.038,.177*d,.309))),.022),(*(q+V((.082,.101*d,.449))),0)],gold)
        gem(q+V((.03,0,.254)),(.146,.141,.229),[lilac,amethyst,rune],7)
        ring(q+V((.031,0,.238)),.199,.017,rune,14,4,.531)
    elif part=='guard':
        p=arm(-1,amethyst,gold)
        gem(p+V((.071,-.061,.303)),(.129,.142,.167),[rune,lilac],7)
        ring(p+V((.071,-.061,.303)),.184,.018,gold,12,4,.593)

def paladin(part):
    if part in ('left','right'):leg(-1 if part=='left' else 1,gold,white,sun)
    elif part=='body':
        cape(white,gold,1.023,1.11)
        harness(gold,blood,sun)
        helmet(white,gold,False)
        ring((-.161,0,1.954),.343,.024,flame,16,5,1.321)
        for j in range(9):
            a=(j-4)*.348
            rod((-.161,.341*sin(a),1.954+.341*cos(a)),(-.187,.479*sin(a),1.954+.479*cos(a)),.032,gold,4,0)
    else:
        d=1 if part=='sword' else -1
        p=arm(d,gold,sun)
        for j in range(3):
            spike([(-.083,.381*d,1.538,.055),(-.188,(.591-j*.063)*d,1.632,.046),(-.339,(.791-j*.114)*d,1.723+j*.087,0)],[gold,white])
        if d==1:
            u=V((.541,.168,.827)).normalized()
            q=pole(p,u,.054,.746,wine)
            start=len(M.tri)
            box(q,(.349,.726,.392),brass,roof=gold)
            box(q,(.355,.308,.454),gold,roof=sun)
            for k in (-1,1):
                r=q+V((0,k*.318,0))
                box(r,(.424,.116,.436),gold,roof=sun)
                box(r+V((0,.064*k,0)),(.357,.041,.354),fire)
                gem(q+V((.176*k,0,.0)),(.083,.113,.143),flame,6)
            for j in range(5):
                s=q+V((.0,(j-2)*.141,.148))
                spike([(*s,.089),(*(s+V((.052,0,.153))),.055),(*(s+V((-.034,.029,.312+.135*(j%2)))),0)],[fire,flame])
            turn(start,q,V((0,0,1)).rotation_difference(u).to_matrix()@Matrix.Rotation(-.791,3,'Z'))
        else: shield(p,scarlet,sun)

def ravager(part):
    if part=='body':
        cape(wine,blood,.86,1)
        harness(mail,leather,steel)
        helmet(dark,brass,False)
        for d in (-1,1):
            spike([(-.06,.20*d,1.90,.13),(-.21,.45*d,2.04,.093),(-.12,.55*d,2.26,.07),(.12,.53*d,2.38,0)],[brass,bone,edge],7)
            for j in range(4):
                x=-.18+j*.104
                oval((x,.295*d,1.41),(.099,.145,.137),[dust,brown,leather,bone][j],6)
                spike([(x,.32*d,1.45,.081),(x-.155,.36*d,1.64+.06*j,0)],bone,5)
            rod((.235,.164*d,1.80),(.27,.026*d,1.73),.024,inferno,5)
        gem((.27,0,1.206),(.093,.12,.177),inferno,6)
    elif part in ('left','right'):leg(-1 if part=='left' else 1,mail,leather,brass)
    else:
        d=1 if part=='sword' else -1
        axe(arm(d,wine,steel),d)

def oracle(part):
    if part=='body':
        cape(azure,ice)
        harness(white,azure,silver)
        hood(azure,edge,False)
        for d in (-1,1):
            for i in range(3):
                spike([(-.11,.20*d,1.44,.072),(-.22,(.42-.04*i)*d,1.73+.08*i,.085),(-.48,(.55-.07*i)*d,2.12+.15*i,0)],[azure,cyan,edge],5)
            gem((.26,.084*d,1.731),(.018,.057,.034),ice,5)
        gem((.255,0,1.31),(.083,.13,.2),cyan,6)
    elif part in ('left','right'):leg(-1 if part=='left' else 1,silver,azure,white)
    elif part=='sword':
        p=arm(1,silver,white)
        q=pole(p,(.44,.39,.91),.038,.88,silver)
        for d in (-1,1):
            spike([(*q,.063),(*(q+V((0,.17*d,.142))),.073),(*(q+V((.02,.22*d,.41))),0)],[silver,cyan],6)
        gem(q+V((0,0,.242)),(.076,.085,.15),ice,5)
    else:
        p=arm(-1,silver,white)+V((.121,-.13,.235))
        ring(p,.22,.028,silver,12,5,1.44)
        gem(p,(.12,.12,.19),cyan,6)

def reaper(part):
    if part=='body':
        cape(plum,amethyst,.97,1)
        harness(ink,shade,lilac)
        hood(ink,amethyst,False)
        for j in range(7):
            a=(j-3)*.52
            p=V((-.18,.327*sin(a),1.85+.28*cos(a)))
            spike([(*p,.069),(*(p+V((-.068,.13*sin(a),.145*cos(a)))),.042),(*(p+V((-.133,.28*sin(a),.32*cos(a)))),0)],[amethyst,rune])
        for d in (-1,1):
            gem((.234,.163*d,1.289),(.05,.072,.095),rune,6)
    elif part in ('left','right'):leg(-1 if part=='left' else 1,ink,plum,lilac)
    elif part=='sword':
        q=pole(arm(1,dark,amethyst),(.22,.56,.81),.044,1.016,ink)
        spike([(*(q+V((-.21,0,0))),.07),(*q,.128),(*(q+V((.343,0,.03))),.104),(*(q+V((.731,0,-.209))),.078),(*(q+V((.992,0,-.569))),0)],[silver,lilac,amethyst,rune],5)
        gem(q+V((0,0,.124)),(.071,.094,.141),rune,6)
    else:
        p=arm(-1,ink,lilac)
        box(p,(.27,.16,.34),plum,roof=lilac)
        for j in (-1,1):box(p+V((.14,0,.132*j)),(.047,.18,.059),gold)
        gem(p+V((.158,0,0)),(.045,.067,.083),rune,6)

def necromancer(part):
    ghost='54ffb3+'
    if part=='body':
        cape(leaf,ghost,.96,1.25)
        harness(dark,moss,bone)
        hood(ink,bone,False)
        oval((.24,0,1.72),(.09,.157,.18),bone,8)
        for d in (-1,1):
            oval((.32,.071*d,1.755),(.035,.054,.058),ink,7)
            gem((.352,.072*d,1.755),(.027,.023,.031),ghost,5)
            for i in range(3):
                spike([(.14,.208*d,1.916,.066),(-.05,(.242+.081*i)*d,2.112,.042),(-.116,(.28+.126*i)*d,2.42-.131*i,0)],[brass,bone,ghost])
                rod((.242,0,1.09+i*.107),(.18,.205*d,1.17+i*.105),.026,bone,5)
        for i in range(5):box((.314,.04*(i-2),1.604),(.052,.026,.07),white)
        gem((.259,0,1.19),(.058,.061,.133),ghost,6)
    elif part in ('left','right'):leg(-1 if part=='left' else 1,dark,leaf,bone)
    else:
        d=1 if part=='sword' else -1
        p=arm(d,mail,bone)
        for j in range(3):
            spike([(.05,.39*d,1.47,.095),(-.039,.48*d,1.61,.076),(-.23,(.47+.135*j)*d,1.835-.07*j,0)],[mail,bone],6)
        if d==1:
            q=pole(p,(.32,.26,.914),.044,.955,ink)
            for j in (-1,1):
                spike([(*q,.075),(*(q+V((0,.227*j,.078))),.047),(*(q+V((0,.149*j,.32))),0)],bone,6)
            gem(q+V((0,0,.183)),(.117,.12,.174),ghost,6)
        else:
            q=p+V((.078,-.1,.17))
            oval(q,(.189,.156,.187),bone,8)
            for j in (-1,1):gem(q+V((.157,j*.064,.047)),(.049,.055,.063),ghost,5)

heroes=[knight,dwarf,ranger,mage,paladin,ravager,oracle,reaper,necromancer]
