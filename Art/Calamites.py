"""Les capitaines et les calamités du Serment des Cendres."""
def crown(o,s=1,c=gold,gemstone=inferno):
    o=V(o)
    ring(o,.29*s,.047*s,c,12,5)
    ring(o+V((0,0,.073*s)),.305*s,.026*s,brass,12,4)
    for j in range(9):
        a=j*tau/9
        p=pt(o,s*.299,a)
        q=pt(o,s*.354,a)+V((0,0,(.369 if j%3==0 else .235)*s))
        rod(p,q,s*.097,c,4,0)
        gem(pt(p,.086*s,a)+V((0,0,.055*s)),(.036*s,.039*s,.06*s),gemstone,5)

def berserker():
    feet(brown,.154,boot,.227)
    gorget(merlot,gold)
    oval((.016,0,1.218),(.271,.417,.371),flush)
    glower(steelred,inferno)
    for d in (-1,1):
        spike([(.031,.211*d,1.786,.127),(-.09,.451*d,1.83,.093),(-.139,.571*d,2.023,.058),(.017,.604*d,2.212,0)],[gold,bone,white],6)
        gem((-.044,.343*d,1.311),(.243,.277,.253),mix(merlot),8,edge=gold)
        for i in range(3):
            rod((.093-i*.117,.387*d,1.438),(.208-i*.187,.588*d,1.708-i*.054),.074,brass,5,0)
        gem((.22,.387*d,1.301),(.073,.093,.103),inferno,5)
        rod((.168,.222*d,1.417),(.27,-.191*d,1.109),.039,oak,5)
        q=V((.371,.493*d,1.01))
        elbow=V((.051,.563*d,1.087))
        rod((0,.383*d,1.364),elbow,.163,flush,7,.13)
        rod(elbow,q,.153,steelred,7,.096)
        gem(q,(.12,.139,.126),boot,6)
        axe(q,d)
    spike([(.249,0,1.48,.139),(.35,0,1.396,.106),(.237,0,1.046,0)],beard,6)
    rod((.332,0,1.724),(.38,0,1.493),.046,brass,5,.019)

def golem():
    granite='4d425a'
    slate='655975'
    for d in (-1,1):
        for i in range(2):
            q=(0,d*.276,.309+.42*i)
            gem(q,(.267,.243,.341),mix(granite),7,edge=fire)
            ring(q,.232,.049,brass,7)
        gem((.14,.283*d,.142),(.38,.264,.16),slate,6,edge=ink)
        gem((.021,.548*d,1.616),(.382,.418,.474),mix(slate),7,edge=fire)
        gem((.127,.808*d,1.195),(.337,.282,.415),mix(granite),7,edge=brass)
        gem((.307,.802*d,.876),(.379,.391,.411),mix(slate),8,edge=fire)
        for j in range(3):
            gem((.533,(.606+.174*j)*d,.685),(.182,.142,.223),granite,5,edge=brass)
            rod((.149-j*.208,.612*d,1.812),(.261-j*.341,.797*d,2.327-j*.088),.137,granite,5,0)
    lathe((0,0,0),(.485,.607,1),[(.599,0,None),(.801,.756,granite),(.957,.91,fire),(1.157,.847,granite),(1.58,1.129,mix(slate)),(1.906,.744,granite),(1.953,0,brass)],8)
    gem((.518,0,1.467),(.114,.277,.289),fire,6,edge=brass)
    gem((.58,0,1.465),(.134,.132,.176),flame,6)
    oval((.127,0,1.991),(.327,.364,.327),granite,7)
    gem((.406,0,2.001),(.106,.236,.1),ink,6)
    gem((.503,0,2.005),(.056,.193,.051),fire,5)
    gem((.387,0,2.159),(.161,.246,.166),slate,6)

def banshee():
    violet='574f9c'
    wisp='96ffdf+'
    glower(violet,wisp)
    oval((0,0,1.124),(.234,.307,.483),violet)
    gem((.342,0,1.477),(.038,.076,.094),wisp,7)
    for j in range(9):
        a=j*tau/9
        p=pt((0,0,.964),.164,a)
        q=pt((-.081,0,.599),.248,a-.426)
        t=pt((-.218,0,.31),.281,a-.812)
        spike([(*p,.134),(*q,.112),(*t,.081),(*(t+V((-.214,.102,.081*cos(a)-.258))),0)],[violet,lilac,wisp])
    for d in (-1,1):
        spike([(.022,.213*d,1.356,.124),(.131,.521*d,1.12,.076),(.383,.562*d,1.36,.069)],[violet,lilac])
        for j in range(4):
            rod((.355,.564*d,1.338),(.561-j*.06,(.538+.052*j)*d,1.548),.031,wisp,5,0)
            p=(.101-.098*j,.182*d,1.777)
            spike([(*p,.121),(-.12-j*.094,(.381+j*.035)*d,1.708,.127),(-.384-j*.091,.352*d,1.284,.093),(-.635-j*.083,.45*d,1.37,0)],[lilac,violet,wisp])
    crown((.03,0,1.791),.904,silver,wisp)

def ratking():
    beast(True)
    crown((.355,0,.727),.817)
    for d in (-1,1):
        gem((-.248,.252*d,.487),(.332,.281,.233),merlot,7,edge=gold)
        spike([(-.433,0,.361,.086),(-.833,.233*d,.355,.052),(-.988,.349*d,.713,.04),(-.706,.317*d,.956,0)],ash)
        o=V((.095,.414*d,.47))
        oval(o,(.244,.191,.218),fur,7)
        gem(o+V((.191,0,.0)),(.144,.124,.118),ash,6)
        for sign in (-1,1):
            gem(o+V((-.061,.144*sign,.133)),(.111,.08,.116),ash,6)
            gem(o+V((.151,.112*sign,.073)),(.052,.043,.041),inferno,5)
            rod(o+V((.248,.048*sign,-.045)),o+V((.296,.074*sign,-.184)),.031,bone,5,0)
    for j in range(4):
        rod((-.114-j*.094,0,.568),(-.291-j*.146,0,.886-j*.073),.09,brass,5,0)

def scythe(o):
    p=V(o)
    q=p+V((.094,-.091,.944))
    rod(p-V((.192,-.04,.907)),q,.05,oak)
    gem(q,(.116,.094,.146),gold,6)
    spike([(*q,.128),(*(q+V((.362,-.139,.042))),.095),(*(q+V((.538,-.441,-.068))),.062),(*(q+V((.579,-.773,-.281))),0)],[edge,silver,inferno],4)
def reaper():
    cape(ink,merlot,1.12,1.222)
    robe(ink,merlot)
    oval((.018,0,1.647),(.304,.344,.36),ink,7)
    skull((.22,0,1.573),.896)
    for d in (-1,1):
        spike([(.096,.241*d,1.359,.159),(.31,.382*d,1.097,.117),(.285,.426*d,.671,0)],[ink,merlot])
        spike([(.196,.219*d,1.414,.084),(-.026,.407*d,1.646,.079),(-.275,.375*d,1.894,0)],[plum,merlot])
    l,r=hands(bone,.073,1.117,.542)
    scythe(r)
    gem(l+V((.047,0,.213)),(.084,.117,.191),inferno,6)

def lich():
    cape(wine,brass,1.089,1.491)
    robe(ink,gold)
    skull((.12,0,1.661),1.141,rune)
    crown((.093,0,1.841),1.134,gold,rune)
    for d in (-1,1):
        gem((0,.339*d,1.321),(.288,.303,.283),mix(plum),8,edge=gold)
        for j in range(4):
            p=(.12-j*.081,(.38+j*.048)*d,1.489-j*.036)
            spike([(*p,.087),(.018-j*.12,(.489+j*.071)*d,1.688,.064),(-.041-j*.161,(.523+j*.085)*d,2.036-j*.039,0)],[gold,bone])
        skull((.22,.447*d,1.361),.478,rune)
        for j in range(6):
            p=(.256+.074*sin(j*.617),.218*d*(1-j*.164),1.404-j*.047)
            gem(p,(.037,.039,.043),gold,5)
        spike([(.031,.32*d,1.391,.126),(-.047,.457*d,.935,.134),(.219,.61*d,.429,0)],[plum,wine])
        for j in range(3):
            blade((.15,.163*d,.941),(.26,(.171+j*.128)*d,.046+j*.092),.065,.066,[brass,plum,gold,wine])
    gem((.342,0,1.124),(.081,.119,.161),rune,6)
    l,r=hands(dust,.088,1.051,.54)
    rod(r+V((-.136,0,-1.119)),r+V((.041,0,.993)),.041,gold,7)
    ring(r+V((.041,0,.987)),.181,.042,gold,10,4,1.394)
    gem(r+V((.041,0,.987)),(.091,.132,.153),rune,8)
    skull(l+V((.061,0,.231)),.562,rune)

def serpent(o,s,c=merlot,g=inferno):
    # Long museau, arcade et doubles cornes arrière
    def P(x,y,z):return V(o)+V((x,y,z))*s
    oval(o,(.31*s,.271*s,.251*s),c,7)
    gem(P(.292,0,-.028),(.279*s,.208*s,.139*s),mix(c),8,edge=ink)
    gem(P(.318,0,-.244),(.252*s,.171*s,.073*s),c,7)
    for d in (-1,1):
        spike([(*P(-.01,.14*d,.09),.114*s),(*P(-.242,.271*d,.272),.073*s),(*P(-.491,.281*d,.436),0)],[gold,bone])
        gem(P(.162,.191*d,.064),(.11*s,.061*s,.079*s),g,6)
        rod(P(.212,.124*d,.124),P(-.026,.301*d,.236),.062*s,c,5,.021*s)
        gem(P(.449,.089*d,.052),(.041*s,.036*s,.036*s),ink,5)
        for j in range(4):
            rod(P(.482-.072*j,.135*d,-.068),P(.492-.072*j,.148*d,-.189+.018*j),.033*s,white,5,0)
    rod(P(.361,0,-.194),P(.619,0,-.318),.047*s,g,5,0)
def hydra():
    scales='29595b'
    venom='86c632'
    oval((-.126,0,.49),(.691,.624,.471),scales,10)
    for i in range(3):
        d=i-1
        p0=V((.088,.199*d,.581))
        p1=V((.383,.394*d,.854))
        p2=V((.014,.731*d,1.201-.141*abs(d)))
        p3=V((.301,.827*d,1.614-.341*abs(d)))
        spike([(*p0,.238),(*p1,.224),(*p2,.183),(*p3,.168)],scales,8)
        for j in range(4):
            q=p1.lerp(p2,j/3)
            rod(q+V((.136,0,0)),q+V((.238,0,.019)),.129,venom,6,.092)
            rod(q-V((.122,0,0)),q+V((-.371,.057*d,.171)),.102,venom,5,0)
        serpent(p3,.907 if d else 1.24,scales,pox)
    for d in (-1,1):
        spike([(-.011,.351*d,.624,.223),(.361,.651*d,.254,.154),(.684,.554*d,.12,.133)],scales,7)
        for j in range(3):
            rod((.581,(.491+j*.081)*d,.103),(.881,(.43+j*.129)*d,.041),.071,bone,6,0)
        spike([(-.422,.21*d,.421,.253),(-.826,.381*d,.23,.159),(-1.069,.671*d,.447,.084),(-.981,.708*d,.759,0)],[scales,scales,venom])

def pontiff():
    robe(white,merlot)
    cape(merlot,gold,1.134,1.241)
    glower(wine,flame)
    section((0,0,1.749),(.348,.341),[(0,0,None),(.088,1,gold),(.307,.853,merlot),(.402,.889,gold),(.843,0,white)],8)
    gem((.301,0,1.969),(.087,.127,.16),gold,6)
    gem((.368,0,1.969),(.069,.077,.106),inferno,6)
    ring((-.217,0,1.941),.657,.042,gold,18,5,1.437)
    for j in range(13):
        a=(j-6)*.28
        p=V((-.196,.65*sin(a),1.941+.65*cos(a)))
        rod(p,p+V((0,.134*sin(a),.134*cos(a))),.044,fire,5,0)
    for d in (-1,1):
        gem((0,.338*d,1.311),(.229,.279,.239),gold,8,edge=merlot)
        for j in range(4):
            p=(.084-j*.062,.344*d,1.413)
            q=(-.171-j*.118,(.594+j*.136)*d,1.931-j*.211)
            rod(p,q,.106,white,5,0)
            gem((.251,(.206+j*.061)*d,1.449-j*.044),(.047,.043,.051),gold,5)
        spike([(.036,.318*d,1.294,.156),(.09,.532*d,1.155,.176),(.113,.647*d,.439,.221)],[white,merlot])
    l,r=hands(merlot,.111,1.366,.566)
    rod(r-V((.073,0,1.425)),r+V((0,0,.703)),.039,gold)
    ring(r+V((0,0,.741)),.171,.035,gold,12,5,1.136)
    gem(r+V((0,0,.741)),(.082,.096,.181),flame,6)
    box(l+V((.063,0,.174)),(.286,.431,.157),gold,roof=merlot)
    gem(l+V((.063,0,.411)),(.14,.166,.194),fire,6)

def wings(origin,scale,c,trim):
    for d in (-1,1):
        def P(x,y,z):return V(origin)+V((x,y*d,z))*scale
        root=P(0,.197,.066)
        wrist=P(-.123,.906,.858)
        tip=P(-.54,1.78,.379)
        spike([(*root,.14*scale),(*wrist,.098*scale),(*tip,0)],trim,6)
        rod(wrist,P(.013,1.101,1.081),.097*scale,bone,5,0)
        prior=root
        for j in range(4):
            q=P(-1.286+.078*j,.496+.388*j,.026+.121*j) if j<3 else tip
            middle=prior.lerp(q,.5).lerp(wrist,.187)
            fold([wrist,prior,middle,q],(wrist+prior+q)/3+V((0,0,.092*scale)),[c,tint(c,.713),tint(c,.814),c],.06,merlot)
            rod(wrist,q,.058*scale,trim,5,.016*scale)
            rod(q,q+V((-.094,.031*d,-.071))*scale,.029*scale,bone,4,0)
            prior=q

def wyrm():
    scales='80283b'
    wings((0,0,.936),1.067,blood,ink)
    oval((0,0,.677),(.816,.534,.565),scales,9)
    spike([(.294,0,.734,.312),(.578,0,1.164,.243),(.751,0,1.538,.216)],scales,8)
    serpent((.867,0,1.584),1.294,scales,flame)
    for j in range(7):
        p=(.594-j*.216,0,1.27-.088*j)
        rod(p,V(p)+V((-.212,0,.323)),.142,fire,5,0)
    spike([(-.512,0,.622,.286),(-1.093,.127,.365,.193),(-1.488,.527,.372,.137),(-1.417,1.049,.759,.083),(-1.127,1.123,.891,0)],[scales,merlot,blood,fire],7)
    for d in (-1,1):
        for j in (-1,1):
            x=.451*j
            p=V((x+.067,.618*d,.148))
            spike([(x,.303*d,.708,.234),(x-.101,.596*d,.444,.211),(*p,.164)],scales,7)
            for k in range(3):
                rod(p+V((0,.089*(k-1),0)),p+V((.332,.155*(k-1),-.121)),.077,bone,5,0)
        for j in range(4):
            rod((.483-.069*j,.112*d,1.143-.116*j),(.803-.057*j,.146*d,1.107-.133*j),.139,brass,6,.084)

def prince():
    wings((-.111,0,1.37),.746,merlot,ink)
    feet(ink,.163,merlot,.224)
    gorget(ink,fire)
    skull((.107,0,1.733),1.246,flame,steelred)
    crown((.041,0,1.929),.827,gold,fire)
    for d in (-1,1):
        spike([(.081,.173*d,1.848,.149),(.033,.386*d,1.929,.124),(-.147,.549*d,2.143,.091),(-.231,.331*d,2.477,0)],[gold,blood,fire],7)
        gem((.013,.419*d,1.298),(.301,.336,.315),mix(ink),8,edge=fire)
        for j in range(3):
            rod((.118-j*.147,.494*d,1.436),(.208-j*.284,(.717+j*.046)*d,1.801),.118,[brass,scarlet,fire][j],5,0)
        skull((.238,.463*d,1.362),.542)
        for j in range(3):
            rod((.247,.021*d,1.173-.112*j),(.147,(.267-j*.021)*d,1.323-.113*j),.033,fire,5)
        spike([(.103,.134*d,.861,.113),(.141,.306*d,.581,.117),(.021,.457*d,.101,0)],[merlot,blood])
    l,r=hands(merlot,.144,.978,.651,.437)
    oval(l+V((.05,0,.209)),(.189,.182,.221),fire)
    for j in range(5):
        rod(l+V((.069,-.161+j*.081,.276)),l+V((-.082,-.141+j*.075,.446+.181*(j%2))),.094,flame,5,0)
    longsword(r,brass,fire)

giants=[berserker,golem,banshee,ratking,reaper,lich,hydra,pontiff,wyrm,prince]
