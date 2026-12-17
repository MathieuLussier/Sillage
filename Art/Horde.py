"""Ennemis de l'Abbaye. Pieds et pattes au niveau du terrain."""
rot='72835d'
pox='ceee49+'
fur='543850'
fang='fae3a8'
ash='8a6582'
merlot='861638'
steelred='66304a'

def skull(o=(.123,0,1.481),s=1,glare=inferno,c=bone):
    def P(x,y,z):return V(o)+V((x,y,z))*s
    gem(P(0,0,.064),(.268*s,.243*s,.268*s),c,8,base=dust,edge=c)
    gem(P(.114,0,-.089),(.155*s,.177*s,.178*s),c,6)
    box(P(.24,0,-.119),(.061*s,.219*s,.076*s),ink)
    for j in range(4):
        box(P(.275,.053*(j-1.5),-.112),(.034*s,.037*s,.052*s),c)
    for d in (-1,1):
        gem(P(.201,.123*d,.052),(.073*s,.104*s,.117*s),ink,6,d*.46)
        gem(P(.259,.144*d,.052),(.047*s,.049*s,.062*s),glare,5,d*.46)
        rod(P(.261,.032*d,.119),P(.159,.193*d,.159),.044*s,c,5,.021*s)
    gem(P(.27,0,-.028),(.021*s,.033*s,.052*s),ink,4)
def feet(c=dark,s=.116,shoes=boot,w=.169):
    for d in (-1,1):
        y=d*w
        q=(.084+.054*d,y,.397)
        rod((0,y,.816),q,s,c,6,s*.842)
        rod(q,(-.063*d,y,.101),s*.897,c,6,s*.672)
        gem(q,(s*1.036,s,s*1.244),shoes,5)
        gem((.064-.079*d,y,.088),(.19,.118,.112),shoes,6)
def hands(c=bone,s=.072,h=.96,distance=.392,reach=.321):
    result=[]
    for d in (-1,1):
        p=V((reach,distance*d,h+.071*d))
        elbow=V((.031,.388*d,1.023))
        rod((0,.24*d,1.314),elbow,s*1.143,c,6,s)
        gem(elbow,(s*1.3,s*1.3,s*1.4),c,5)
        rod(elbow,p,s,c,6,s*.851)
        gem(p,(s*1.5,s*1.31,s*1.56),c,6)
        result.append(p)
    return result
def skeleton(c=bone):
    feet(c,.067,c)
    gem((0,0,.752),(.153,.238,.133),c,7)
    rod((0,0,.741),(.013,0,1.497),.074,c,7)
    gem((0,0,1.126),(.136,.199,.264),shade,8)
    for j in range(3):
        lathe((0,0,.989+.093*j),(.171+j*.01,.226+j*.02,.044),[(-1,0,None),(-.418,1,dust),(.532,1,c),(1,0,c)],7)
    oval((0,0,1.334),(.193,.28,.105),scarlet,6)
    panel([(.153,-.112,.806),(.153,.112,.806),(.192,.083,.494),(.204,-.109,.408)],(.222,0,.659),[wine,scarlet,blood])
def cutlass(p,c=silver,sign=1):
    q=V((.34,.147*sign,.744))
    rod(p-q*.226,p+q*.193,.041,boot,5)
    rod(p+q*.179-V((0,.186,0)),p+q*.179+V((0,.186,0)),.039,brass,5)
    rod(p+q*.181,p+q*.695,.054,c,4,.109)
    rod(p+q*.695,p+q,.109,c,4,0)
def gorget(c=merlot,trim=brass):
    section((0,0,0),(.213,.288),[(.643,0,None),(.662,1.123,trim),(.86,.889,c),(.961,.942,boot),(1.298,1.218,mix(c)),(1.41,.859,trim),(1.412,0,c)],7)
    for d in (-1,1):
        gem((0,.323*d,1.301),(.201,.185,.181),mix(c),6,edge=trim)
        rod((0,.357*d,1.378),(0,.52*d,1.609),.073,trim,5,0)
    gem((.224,0,1.184),(.071,.102,.124),inferno,5)

def bones():
    skeleton()
    skull()
    l,r=hands()
    cutlass(r)
    gem((0,-.303,1.299),(.194,.15,.142),merlot,6,edge=blood)
def lancer():
    feet()
    gorget(steelred)
    skull()
    section((.124,0,1.618),(.266,.27),[(-.036,0,None),(0,1.091,brass),(.116,1,dark),(.164,.734,steelred),(.194,0,steelred)])
    spike([(.111,0,1.746,.083),(-.141,0,1.894,.063),(-.399,0,1.79,0)],blood)
    l,r=hands(merlot,.086,.993,.302,.171)
    p=r+V((.533,0,.514))
    rod(r-V((.633,0,.653)),p,.038,oak,6)
    rod(p,p+V((.135,0,.2)),.094,edge,4,0)
    panel([p,p-V((.225,0,.219)),p-V((.204,-.251,.111)),p-V((-.029,-.248,-.015))],p-V((.064,-.088,.081)),blood)
    rod(l-V((.089,0,0)),l+V((.064,0,0)),.261,brass,9)
    gem(l+V((.089,0,0)),(.111,.253,.253),merlot,8)
def archer():
    skeleton(dust)
    skull()
    oval((-.051,0,1.518),(.271,.293,.341),merlot,7)
    gem((.054,0,1.704),(.294,.288,.154),scarlet,7,edge=blood)
    l,r=hands(dust,.066,.944,.325,.284)
    p=l+V((.038,0,.117))
    for d in (-1,1):
        tip=p+V((-.214,-.25*d,.62*d))
        mid=p+V((.028,-.152*d,.387*d))
        rod(p,mid,.037,brass,5)
        rod(mid,tip,.038,bone,5,.013)
        rod(tip,p+V((-.216,0,0)),.013,bone,4)
    rod(r+V((0,0,-.298)),r+V((.056,0,.323)),.024,oak,5)
    rod(r+V((.056,0,.323)),r+V((.081,0,.489)),.063,fire,4,0)

def ghoul():
    feet(rot,.153,shade,.219)
    oval((0,0,.914),(.463,.539,.57),rot,9)
    skull((.173,0,1.471),1.046,pox,rot)
    for d in (-1,1):
        gem((.213,d*.252,1.207),(.162,.162,.102),merlot,7)
        for j in range(3):
            gem((.382,d*(.053+j*.132),.816+.178*(j%2)),(.081,.084,.127),pox,5)
        spike([(-.021,.384*d,1.292,.166),(-.106,d*.604,.944,.141),(.066,.65*d,.596,.096),(.193,.62*d,.426,0)],[rot,shade,dust])
    ring((0,0,.826),.481,.045,boot,10)

def beast(rat=False):
    c=fur if rat else '36223b'
    h=.333 if rat else .516
    oval((-.079,0,h),(.591,.291,.318),c,8)
    head=V((.419,0,h+.175))
    oval(head,(.29,.26,.27),c,7)
    gem(head+V((.21,0,-.08)),(.274,.144,.137),ash if rat else steelred,6)
    gem(head+V((.433,0,-.048)),(.065,.084,.062),ink,6)
    for d in (-1,1):
        for j in (-1,1):
            x=-.082+.315*j
            q=(x+.04*d,.181*d,.186)
            rod((x,.183*d,h),q,.153,c,6,.069)
            rod(q,(x+.041*d,.19*d,.057),.078,c,6,.071)
            gem((x+.04*d+.046,.19*d,.061),(.132,.091,.076),ash,5)
        if rat:
            gem(head+V((-.114,.216*d,.204)),(.131,.138,.164),ash,7)
            gem(head+V((-.058,.22*d,.238)),(.091,.111,.118),merlot,6)
            box(head+V((.387,d*.038,-.184)),(.052,.062,.144),bone)
        else:
            rod(head+V((-.047,.143*d,.143)),head+V((-.214,.264*d,.491)),.124,c,5,0)
            for j in range(3):
                rod((.154-j*.117,d*.223,h+.136),(-.198-j*.147,d*.365,h+.297-j*.089),.108,merlot,5,0)
            rod(head+V((.308,d*.083,-.107)),head+V((.317,d*.144,-.241)),.041,bone,5,0)
        gem(head+V((.175,.169*d,.073)),(.071,.062,.055),inferno,6)
    if rat:spike([(-.53,0,.342,.063),(-.749,.162,.241,.052),(-.867,.384,.321,.041),(-.522,.502,.447,0)],ash)
    else:spike([(-.416,0,.497,.123),(-.768,0,.591,.131),(-.98,.159,.925,0)],[c,ash])
def wolf():beast()
def rat():beast(True)

def warden():
    feet()
    gorget(mail,gold)
    skull(c=dust)
    gem((.036,0,1.74),(.287,.321,.207),merlot,7,edge=gold)
    l,r=hands(brown,.096)
    cutlass(r,steel)
    box(l+V((.16,0,.043)),(.143,.613,1.07),brass)
    box(l+V((.243,0,.052)),(.042,.512,.999),merlot)
    gem(l+V((.281,0,.055)),(.076,.179,.229),gold,6)
    for d in (-1,1):
        rod(l+V((.266,0,.091)),l+V((.266,.203*d,.412)),.042,gold,5)

def gravedigger():
    feet()
    gorget(oak,steel)
    skull((.182,0,1.491),1.14)
    lathe((.003,0,1.703),(.452,.461,1),[(-.071,0,None),(0,1,oak),(.083,.559,boot),(.154,.546,merlot),(.346,.512,boot),(.353,0,oak)],8)
    l,r=hands(steelred,.114)
    q=r+V((.089,0,.494))
    rod(r+V((-.141,0,-.809)),q,.049,leather,5)
    panel([q+V((0,-.187,.0)),q+V((0,.187,0)),q+V((.043,.159,.25)),q+V((.059,0,.372)),q+V((.043,-.159,.25))],q+V((.138,0,.137)),[steel,silver,mail,steel])
    rod(l,l-V((0,0,.229)),.022,gold,5)
    gem(l-V((0,0,.372)),(.138,.141,.184),fire,6,edge=brass)
    gem((-.31,0,1.104),(.231,.347,.436),brown,6)

def robe(c,trim):
    section((0,0,0),(.36,.384),[(0,0,None),(.02,1.139,ink),(.083,1.106,trim),(.739,.712,mix(c)),(.923,.692,boot),(1.241,.913,c),(1.418,.819,mix(c)),(1.449,0,trim)])
    panel([(.253,-.082,1.24),(.253,.082,1.24),(.401,.114,.151),(.401,-.114,.151)],(.343,0,.642),[trim,c,trim,trim])
    gem((.328,0,1.162),(.042,.089,.126),inferno,5)

def glower(c,power):
    oval((-.01,0,1.591),(.315,.31,.371),c,7)
    oval((.188,0,1.541),(.185,.23,.225),ink,7)
    for d in (-1,1):
        gem((.344,.109*d,1.598),(.056,.079,.043),power,6)
        rod((.063,.272*d,1.721),(.279,0,1.778),.046,c,5)
def inquisitor():
    robe(wine,gold)
    glower(merlot,fire)
    section((0,0,1.776),(.263,.254),[(0,0,None),(.01,1,gold),(.19,.936,merlot),(.222,.92,brass),(.671,0,scarlet)],7)
    l,r=hands(merlot,.12)
    rod(r-V((0,0,.887)),r+V((0,0,.791)),.039,gold,7)
    ring(r+V((0,0,.851)),.168,.041,gold,8,4,pi/2)
    gem(r+V((0,0,.851)),(.134,.103,.129),fire,6)
    box(l+V((.051,-.045,.12)),(.207,.354,.201),wine,roof=gold)
def crossbow():
    feet()
    gorget(leather)
    glower(boot,inferno)
    gem((.08,0,1.758),(.332,.332,.164),steelred,7,edge=brass)
    hands(brass,.094,1.078,.177,.295)
    box((.402,0,1.12),(.818,.184,.138),oak)
    for d in (-1,1):
        rod((.612,0,1.159),(.371,.496*d,1.159),.064,steel,6,.042)
        rod((.371,.496*d,1.159),(.121,0,1.193),.014,bone,4)
    rod((.124,0,1.229),(.74,0,1.229),.027,gold,6)
    rod((.74,0,1.229),(.882,0,1.229),.081,fire,5,0)
def alchemist():
    feet()
    gorget(rot)
    glower(rot,pox)
    for d in (-1,1):
        gem((.304,.104*d,1.581),(.093,.12,.117),brass,7)
        gem((.368,.104*d,1.581),(.064,.082,.079),pox,7)
        gem((-.268,d*.151,1.271),(.167,.172,.527),moss,7,edge=boot)
    rod((.328,0,1.495),(.542,0,1.342),.106,dust,5,0)
    for p in hands(rot,.103):
        oval(p+V((.07,0,.136)),(.171,.155,.163),pox,6)
        rod(p+V((.068,0,.221)),p+V((.068,0,.364)),.072,brass,6)
def witch():
    robe('5f295e',amethyst)
    glower(plum,rune)
    lathe((0,0,1.799),(.593,.604,1),[(0,0,None),(.012,1,plum),(.064,.534,amethyst),(.224,.402,plum),(.26,.391,gold),(.464,.184,shade),(.475,0,shade)],10)
    spike([(.036,0,2.132,.153),(-.161,.01,2.384,.107),(-.399,.086,2.361,0)],plum)
    l,r=hands(amethyst,.105)
    gem(l+V((.091,0,.274)),(.161,.16,.158),rune,6)
    rod(r-V((.152,0,.928)),r+V((.11,0,.924)),.046,oak)
    gem(r+V((.11,0,.956)),(.132,.116,.221),rune,6)
def blackknight():
    feet(ink,.127)
    gorget(ink,blood)
    hands0=hands(steelred,.091)
    for d in (-1,1):
        spike([(.011,.221*d,1.691,.113),(-.136,.378*d,1.849,.084),(-.13,.399*d,2.134,0)],[merlot,blood])
    glower(ink,inferno)
    rod((.332,0,1.738),(.363,0,1.346),.036,steelred,6)
    cutlass(hands0[1],inferno)
    cutlass(hands0[0],silver,-1)
def hermit():
    robe('375064',dust)
    glower('36526a',fire)
    spike([(.29,0,1.463,.149),(.374,0,1.245,.13),(.43,-.132,.956,0)],[dust,bone])
    for p in hands(steel,.124,1.169,.519):
        gem(p+V((0,0,.174)),(.172,.172,.19),fire,6,edge=gold)
    ring((0,0,1.903),.464,.037,gold,10)
    for i in range(6):gem(pt((0,0,1.903),.464,i*pi/3),(.071,.07,.095),flame,5)
def occultist():
    robe(ink,amethyst)
    glower(plum,rune)
    for d in (-1,1):
        spike([(0,.141*d,1.764,.092),(.018,.327*d,1.963,.074),(.114,.256*d,2.241,0)],[amethyst,lilac])
    for p in hands(shade,.096,1.049,.397):
        rod(p,p+V((.091,0,.273)),.047,lilac,6)
    gem((.457,0,1.087),(.235,.253,.261),ink,8,edge=rune)
    ring((.457,0,1.087),.318,.031,rune,10,4,.626)
    ring((.457,0,1.087),.391,.021,lilac,12,4,-.791)

horde=[bones,lancer,archer,ghoul,wolf,warden,rat,gravedigger,inquisitor,crossbow,alchemist,witch,blackknight,hermit,occultist]
