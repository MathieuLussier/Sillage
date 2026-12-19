"""The original FenCreatures.inl assemblies in the unit frame of the actor.

Solid pieces come from the same generated facet files. Rings, warning lines,
orbital motion and light flashes belong to the live renderer. Scale is ONE
for the elites and for a single swarm insect. Do not scale by enemy radius.
"""
from math import radians
from mathutils import Vector as V, Matrix
from CreatureForms import SIDES, facets, weight_at

SOURCES={'fxBolt':'Effects','WardenMask':'Fen','Sedge':'Fen','RookWing':'Watch',
         'MarshRoot':'Marsh','MarshOrchid':'Marsh','MarshCap':'Marsh',
         'MarshLantern':'Marsh','FenMoth':'Reliefs'}


class Fen:
    def __init__(self,model):
        self.rig=model

    def part(self,name,bone,offset,size=1,rotation=None,tint=0xffffff,glow=0):
        if isinstance(size,(int,float)):size=(size,)*3
        basis=Matrix.Diagonal(V(size))
        if rotation is not None:basis=rotation@basis
        p=V(offset)
        tint=tint.to_bytes(3,'big')
        for verts,colour,light in facets(SOURCES[name],name):
            corners=tuple(p+basis@v for v in verts)
            if basis.determinant()<0:corners=corners[::-1]
            rgb=tuple(round(a*b/255) for a,b in zip(colour,tint))
            self.rig.tris.append((corners,rgb,max(light,glow)))
            self.rig.groups.append(bone)

    def solid(self,bone,p,size,tint,glow=0):
        self.part('fxBolt',bone,p,size,tint=tint,glow=glow)

    def joint(self,bone,p,q,width,tint):
        start,end=V(p),V(q)
        direction=end-start
        self.part('fxBolt',bone,(start+end)*.5,(width,width,.64*direction.length),
                  direction.to_track_quat('Z','Y').to_matrix(),tint)

    def chain(self,d,hip,knee,ankle,width,tint,accent,front=False,stance=True,bend=1):
        a,b,c=self.rig.limb(d,hip,knee,ankle,front,stance,bend)
        self.joint(a,hip,knee,width,tint)
        self.joint(b,knee,ankle,.83*width,accent)
        self.solid(b,knee,.72*width,tint)
        return a,b,c

    def wings(self):
        # RookWing and FenMoth are pairs meeting at a single thorax. Keep
        # ambient flight at the existing C++ pivot (including altitude).
        m=self.rig
        swarm=m.key=='breed3'
        bird=m.key in ('crow','rook')
        m.gait='fly'
        if swarm:
            m.bone('chest','root',(0,0,0),(.11,0,0))
            self.solid('chest',(0,0,0),(.23,.16,.15),0x512544)
            self.solid('chest',(0,0,.12),.098,0xffc856,.48)
        if m.key=='crow':
            m.bone('chest','root',(0,0,0),(.116,0,.035))
            m.bone('head','chest',(.128,0,.061),(.266,0,.117))
            m.bone('tail','chest',(-.14,0,0),(-.407,0,0))
            self.solid('chest',(0,0,0),(.33,.148,.19),0x465978)
            self.solid('head',(.21,0,.109),.15,0x263852)
            self.solid('head',(.356,0,.096),(.109,.062,.055),0xd79e52)
            self.solid('tail',(-.29,0,0),(.23,.12,.055),0x263854)
        size=1.25 if swarm else 1.
        span=(.81 if bird else .267)*size
        for d,s in SIDES:
            base=V((0,0,0))
            wrist=V((0,.48*span*d,0))
            tip=V((0,span*d,0))
            a=m.bone('wing'+s,'chest' if swarm or m.key=='crow' else 'root',base,wrist)
            b=m.bone('wing.tip'+s,a,wrist,tip)
            self.part('RookWing' if bird else 'FenMoth',weight_at(wrist*.52,wrist*1.61,a,b),base,(size,d*size,size))

    def wisp(self):
        # A carved floating mask, one rigid mineral piece. Keep the complete
        # silhouette, both eyes, and the C++ soul ribbon on the same pivot.
        m=self.rig
        m.gait='hover'
        m.bone('head','root',(0,0,0),(.156,0,.11))
        self.part('WardenMask','head',(0,0,0))

    def little_toad(self):
        # Origin is the moving centre in LivingFen. The leap and shrink are
        # applied once by the stage, only internal flexion is keyed here.
        m=self.rig
        m.gait='hop'
        m.body((-.099,0,-.04),(0,0,0),(.051,0,.047))
        self.solid('chest',(0,0,0),(.19,.17,.138),0x77a24e)
        for d,s in SIDES:
            eye=V((.074,.086*d,.082))
            self.solid('head',eye,.059,0xffda56)
            self.solid('head',eye+V((.029,0,0)),.037,0x191428)
            a,b,c=self.chain(d,(-.11,.091*d,-.046),(-.053,.133*d,-.095),
                             (-.16,.149*d,-.118),.048,0x4c7246,0x557743,False,False)
            self.solid(a,(-.11,.121*d,-.061),(.13,.074,.081),0x4c7246)
            self.solid(c,(-.14,.149*d,-.118),(.076,.046,.019),0x4c7246)
            a,b,c=self.chain(d,(.066,.106*d,-.041),(.054,.136*d,-.096),
                             (.115,.127*d,-.119),.036,0x4c7246,0x77a24e,True,False)
            self.solid(c,(.125,.127*d,-.119),(.043,.031,.016),0x4c7246)

    def crab(self):
        m=self.rig
        m.gait='trot'
        m.body((-.25,0,.42),(0,0,.45),(.16,0,.61))
        rust,copper,ivory=0xb24627,0xe07b33,0xead69b
        self.solid('chest',(0,0,.45),(.61,.76,.37),rust)
        self.solid('chest',(-.14,0,.65),(.45,.58,.26),copper)
        for d,s in SIDES:
            pinch=.33 if d>0 else .23
            claw=V((.52,.69*d,.59))
            elbow=V((.19,.59*d,.42))
            shoulder=V((.08,.36*d,.45))
            a,b,c=m.limb(d,shoulder,elbow,claw,True,False,names=('claw.arm','claw.elbow','claw'))
            self.joint(a,shoulder,elbow,.15,rust)
            self.joint(b,elbow,claw,.135,rust)
            self.solid(c,claw,(pinch*1.2,pinch,pinch),copper)
            for tooth in (-1,1):
                tip=claw+V((.41,tooth*.13,.12))
                finger=m.bone(('pincer.outer' if d==tooth else 'pincer.inner')+s,c,claw,tip)
                self.joint(finger,claw,tip,.094,ivory)
            eye=(.26,.26*d,.81)
            self.joint('head',(.2,.22*d,.45),eye,.082,0x201727)
            self.solid('head',eye,(.087,.073,.084),0xffc856,.33)
            for j in (-1,1):
                ankle=(.38*j,.803*d,.078)
                _,_,toe=self.chain(d,(.112*j,.39*d,.45),(.27*j,.71*d,.55),ankle,.136,rust,0x201727,j>0,True,-j)
                self.solid(toe,ankle,(.094,.073,.078),0x201727)

    def hound(self):
        m=self.rig
        maw=m.key=='breed2'
        m.gait='trot'
        h=.32 if maw else .58
        hide,ridge=(0x327665,0x85ad5b) if maw else (0x403451,0xab6894)
        neck=V((.36,0,h+(.09 if maw else .25)))
        jaws=neck+V((.33,0,.04))
        m.body((-.38,0,h),(-.046,0,h),(.23,0,h+.056))
        m.bone('jaw','head',neck+V((0,0,-.07)),jaws+V((.32,0,-.16)))
        self.solid(weight_at(V((-.44,0,h)),V((.19,0,h)),'pelvis','chest'),
                   (-.11,0,h),(.99,.48,.29) if maw else (.76,.32,.38),hide)
        self.solid('head',neck,(.51,.37,.39),ridge)
        self.solid('head',jaws,(.63 if maw else .37,.34 if maw else .26,.2),hide)
        self.solid('jaw',jaws+V((0,0,-.13)),(.49 if maw else .29,.235,.12),0xead69b)
        for d,s in SIDES:
            self.solid('head',neck+V((.24,.215*d,.16)),(.1,.073,.077),0xffc856,.42)
            if maw:
                for k in range(3):
                    self.solid('head',jaws+V((.19*k,.21*d,-.097)),(.048,.045,.11),0xead69b)
            else:self.joint('head',neck,neck+V((-.18,.29*d,.52)),.15,hide)
            for j in (-1,1):
                ankle=(.46*j,.32*d,.088)
                _,_,toe=self.chain(d,(.38*j,.19*d,h),(.42*j-.125*j,.352*d,h*.62),ankle,
                                     .154,hide,ridge,j>0,True,-j)
                self.solid(toe,ankle,(.148,.096,.088),ridge)
        whip=(-.95,0,h+.14)
        end=(-1.43,0,h+(-.11 if maw else .41))
        m.bone('tail','pelvis',(-.25,0,h),whip)
        m.bone('tail.tip','tail',whip,end)
        self.joint('tail',(-.25,0,h),whip,.25,hide)
        self.joint('tail.tip',whip,end,.14,ridge)
        if maw:
            for k in range(4):
                self.solid('chest' if k<2 else 'pelvis',(-.25*k,0,h+.21),(.13,.17,.22),ridge)

    def oak(self):
        m=self.rig
        m.body((0,0,1.34),(0,0,1.48),(.17,0,1.57))
        oak,leaf=0x634233,0x81914c
        self.solid('chest',(0,0,1.34),(.72,.78,.96),oak)
        self.part('MarshRoot','chest',(-.15,0,1.6),(.59,.67,.77),Matrix.Rotation(radians(90),3,'Z'))
        self.part('Sedge','head',(-.12,0,2.15),.96)
        self.part('WardenMask','head',(.55,0,1.57),1.31)
        self.part('MarshOrchid','head',(-.03,.16,2.17),.69)
        for d,s in SIDES:
            ankle=(.03,.47*d,.25)
            _,_,toe=self.chain(d,(0,.25*d,1.34),(.093,.41*d,.746),ankle,.39,oak,oak)
            self.solid(toe,ankle,(.43,.31,.25),leaf)
            shoulder=(0,.68*d,1.65)
            fist=(.32,d,.49)
            a,b,c=self.chain(d,shoulder,(.042,.92*d,1.03),fist,.28,oak,oak,True,False)
            self.solid(a,shoulder,(.53,.42,.45),leaf)
            self.solid(c,fist,(.35,.37,.43),oak)
            self.part('Sedge',a,(0,.68*d,1.82),.58)

    def cloaked(self):
        m=self.rig
        singer=m.key=='breed5'
        m.gait='float'
        m.body((0,0,.754),(0,0,.956),(.04,0,1.19))
        cloth,trim=(0x603078,0xd069a4) if singer else (0x235769,0xbcaf78)
        cape=m.fabric(V((-.05,0,.94)),V((-.241,0,.486)),V((-.42,0,.15)))
        self.solid('chest',(0,0,.84),(.41,.51,.75),cloth)
        self.solid('head',(.06,0,1.37),(.46,.43,.49),cloth)
        self.part('WardenMask','head',(.285,0,1.37),.93)
        if singer:
            self.solid('head',(0,0,1.64),(.74,.78,.18),trim)
            self.joint('head',(0,0,1.55),(-.41,0,2.27),.44,cloth)
        else:
            self.part('MarshCap','head',(-.28,0,1.38),.7)
            for rib in range(3):
                self.solid('chest',(-.12,0,1.11-.15*rib),(.46,.53,.063),0xead69b)
        for d,s in SIDES:
            palm=(.25,.59*d,.83)
            _,_,c=self.chain(d,(0,.19*d,1.15),(.045,.442*d,.931),palm,.18,cloth,cloth,True,False)
            self.solid(c,palm,.13,trim)
            self.joint(cape,(-.05,.19*d,.94),(-.42,.4*d,.15),.26,cloth)
        if singer:
            m.bone('lantern','hand.R',(.25,.59,.83),(.16,.55,.308))
            self.part('MarshLantern','lantern',(.16,.55,.308),.91)

    def toad(self):
        m=self.rig
        m.gait='trot'
        m.body((-.42,0,.36),(.04,0,.39),(.24,0,.42))
        m.bone('jaw','head',(.04,0,.38),(.57,0,.23))
        hide,patch,dark=0x658632,0xcabd4d,0x201727
        self.solid('chest',(0,0,.39),(.7,.63,.332),hide)
        self.solid('head',(.32,0,.52),(.47,.58,.34),hide)
        self.solid('head',(.33,0,.36),(.49,.56,.11),dark)
        self.solid('jaw',(.35,0,.26),(.47,.46,.17),patch)
        for d,s in SIDES:
            eye=V((.38,.32*d,.78))
            self.solid('head',eye,(.2,.21,.21),patch)
            self.solid('head',eye+V((.11,0,.07)),(.14,.1,.11),dark)
            self.solid('head',eye+V((.14,0,.16)),(.058,.052,.063),0x43ffeb,.63)
            haunch=(-.42,.51*d,.36)
            a,b,c=self.chain(d,haunch,(-.102,.518*d,.247),(-.43,.69*d,.101),.145,patch,patch)
            self.solid(a,haunch,(.44,.31,.31),hide)
            self.solid(c,(-.43,.69*d,.101),(.206,.116,.101),patch)
            a,b,c=self.chain(d,(.21,.28*d,.39),(.071,.487*d,.219),(.54,.53*d,.085),.123,hide,hide,True,True,-1)
            self.solid(c,(.54,.53*d,.085),(.16,.112,.085),hide)
        self.part('MarshCap','pelvis',(-.28,0,.67),.53)

    def mask(self):
        m=self.rig
        m.body((0,0,.625),(0,0,.878),(0,0,1.184))
        cloth=m.fabric(V((0,0,1.04)),V((0,0,.45)),V((0,0,.12)),'pelvis','cape.skirt')
        self.solid(cloth,(0,0,.755),(.39,.41,.671),0x41203c)
        self.solid('chest',(0,0,1.08),(.39,.56,.29),0xcb6929)
        self.solid('head',(0,0,1.35),(.41,.41,.56),0x982f26)
        self.part('WardenMask','head',(.23,0,1.21),.84)
        for d,s in SIDES:
            ankle=(0,.18*d,.18)
            _,_,toe=self.chain(d,(0,.14*d,.625),(.089,.163*d,.354),ankle,.093,0x39293b,0x41203c)
            self.solid(toe,ankle,(.27,.17,.18),0x39293b)
            _,_,hand=self.chain(d,(0,.29*d,1.1),(.066,.438*d,.823),(.23,.5*d,.83),.109,0x982f26,0x41203c,True,False)
            self.solid(hand,(.23,.5*d,.83),.113,0x39293b)
        self.solid('hand.R',(.23,.5,.901),(.065,.066,.783),0x8f4b36)
        self.solid('hand.R',(.23,.5,1.59),(.16,.16,.28),0xffc856,.93)


def create(model):
    f=Fen(model)
    routes={'breed1':f.crab,'breed2':f.hound,'breed3':f.wings,'breed4':f.oak,
            'breed5':f.cloaked,'breed6':f.cloaked,'breed7':f.toad,'breed8':f.hound,
            'toad':f.little_toad,'crow':f.wings,'wisp':f.wisp,'rook':f.wings,'moth':f.wings,'ironmask':f.mask}
    routes[model.key]()
    return model
