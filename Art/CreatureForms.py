"""Anatomical bind maps for the art already in the game.

Data in Fleet is normalized once by Forge.Model.finish, unlike the Regent.
Ranges in this file refer to complete authoring primitives only. An edit to
geometry, colour, order or reliefs requires an explicit bind review. Never use
a vertex index from an optimized or cooked UE asset as a semantic label.
"""
from pathlib import Path
from functools import lru_cache
from hashlib import sha256
import json
from mathutils import Vector as V

ART = Path(__file__).resolve().parent
REST = json.loads((ART / 'CreatureRest.json').read_text())
SIDES = ((-1, '.L'), (1, '.R'))


@lru_cache(None)
def rows(source):
    meshes = {}
    for line in (ART / (source + '.txt')).read_text(encoding='ascii').splitlines():
        if line.startswith('mesh '):
            name = line.split()[1]
            meshes[name] = []
        elif line.strip():
            meshes[name].append(line)
    return meshes


@lru_cache(None)
def facets(source, name):
    def read(line):
        a = list(map(float, line.split()))
        return tuple(V(a[i:i+3]) for i in (0, 3, 6)), tuple(int(v) for v in a[9:12]), a[12]
    return [read(line) for line in rows(source)[name]]


def blend(a, b, t):
    if t <= .001: return a
    if t >= .999: return b
    return ((a, 1. - t), (b, t))


def weight_at(anchor, along, a, b):
    axis = along - anchor
    return lambda v: blend(a, b, (v - anchor).dot(axis) / axis.length_squared)


class Anatomy:
    def __init__(self, key):
        self.key = key
        self.kind = int(key[3:]) if key.startswith('foe') else key
        self.bones = {}
        self.tris = []
        self.groups = []
        self.legs = []  # upper, lower, end, diagonal offset, bend direction
        self.gait = 'biped'
        self.metres = 1. / REST.get(key, {}).get('radial', 1.)
        self.floor = REST.get(key, {}).get('minimum_z', 0.)
        self.bone('root', None, (0, 0, 0), (.17, 0, 0))

    def append_mesh(self, name):
        entry = REST[name]
        src = 'Fleet' if name.startswith('foe') else 'Vault'
        outline = rows('Reliefs').get(name, [])
        assert len(outline) == entry.get('relief', 0)
        assert len(rows(src)[name]) == entry['base']
        digest = sha256(('\n'.join(rows(src)[name] + outline)).encode('ascii')).hexdigest()
        if digest != entry['hash']:
            raise ValueError(f'{name}: changed source or order. Review named attachments before rebinding.')
        start = len(self.tris)
        self.tris.extend(facets(src, name))
        if outline: self.tris.extend(facets('Reliefs', name))
        self.groups.extend(['chest'] * (len(self.tris) - start))
        return start

    def bind(self, first, end, name):
        assert 0 <= first < end <= len(self.tris), (self.key, first, end)
        self.groups[first:end] = [name] * (end-first)

    def p(self, x, y, z):
        return V((x, y, z-self.floor)) * self.metres

    def bone(self, name, parent, a, b):
        assert not parent or parent in self.bones, (self.key, parent)
        assert name not in self.bones and (V(b)-V(a)).length > 1.e-4, (self.key, name)
        self.bones[name] = (parent, V(a), V(b))
        return name

    def body(self, hips, chest, head):
        self.bone('pelvis', 'root', hips, chest)
        self.bone('chest', 'pelvis', chest, head)
        self.bone('head', 'chest', head, V(head)+V((.15, 0, .13))*self.metres)

    def limb(self, d, upper, middle, tip, front=False, grounded=True, bend=1, names=None):
        suffix = '.L' if d < 0 else '.R'
        if not names: names = ('upper_arm', 'forearm', 'hand') if front else ('thigh', 'shin', 'foot')
        a, b, c = (k+suffix for k in names)
        self.bone(a, 'chest' if front else 'pelvis', upper, middle)
        self.bone(b, a, middle, tip)
        self.bone(c, b, tip, V(tip)+V((.11, 0, 0))*self.metres)
        if grounded:
            self.legs.append((a, b, c, .5 if (d < 0) == front else 0., bend))
        return a, b, c

    def fabric(self, anchor, middle, hem, parent='chest', name='cape'):
        self.bone(name, parent, anchor, middle)
        self.bone(name+'.tip', name, middle, hem)
        seam = weight_at(anchor, middle, parent, name)
        tail = weight_at(middle, hem, name, name+'.tip')
        return lambda v: seam(v) if v.z > middle.z else tail(v)

    def statue(self):
        i = self.kind
        self.append_mesh(self.key)
        if i in (4, 6, 18): self.beast()
        elif i in (21, 23): self.drake()
        else: self.humanoid()
        return self

    def humanoid(self):
        i, p = self.kind, self.p
        y = {3:.219, 15:.227, 16:.276, 24:.224}.get(i, .169)
        if i == 16:
            self.body(p(0, 0, .895), p(0, 0, 1.14), p(.126, 0, 1.764))
            self.bind(868, 978, 'head')
            for d, start in ((-1, 0), (1, 370)):
                a, b, c = self.limb(d, p(0, y*d, .91), p(0, y*d, .519), p(.02, y*d, .15))
                self.bind(start, start+84, b)
                # The base of the lower rock is flush with the sole, unlike
                # the raised toe slab. Keep the base planted with the boot.
                self.bind(start,start+28,weight_at(p(0,d*y,.0),p(0,d*y,.26),c,b))
                self.bind(start+84, start+168, a)
                self.bind(start+168, start+192, c)
                a, b, c = self.limb(d, p(.02, .53*d, 1.64), p(.083, .737*d, 1.32),
                                    p(.25, .80*d, .955), True, False)
                self.bind(start+192, start+220, a)
                self.bind(start+220, start+248, b)
                self.bind(start+248, start+370, c)
                for k in range(3):
                    self.bind(start+300+30*k, start+310+30*k, a)
            return
        self.body(p(0,0,.816), p(0,0,.969), p(.015,0,1.371))
        if i in (8, 11, 13, 14, 17, 19, 20, 22):
            self.gait = 'float'
        else:
            for d, suffix in SIDES:
                start = (428 if i==24 else 0) + (92 if d>0 else 0)
                a, b, c = self.limb(d, p(0,d*y,.816), p(.084+.054*d,d*y,.397), p(-.063*d,d*y,.101))
                self.bind(start, start+24, a)
                self.bind(start+24, start+68, b)
                self.bind(start+68, start+92, c)
        # Neck base, hood, plume, brow, crown. Vials on the back stay on the trunk.
        heads = {0:(400,680),1:(342,720),2:(400,750),3:(238,518),5:(342,650),7:(342,686),
                 8:(124,338),9:(342,542),10:(342,692),11:(124,446),12:(526,822),13:(124,346),
                 14:(124,396),15:(390,562),17:(0,172),19:(280,602),20:(280,1028),
                 22:(280,858),24:(770,1518)}
        self.bind(*heads[i], 'head')
        if i in (0,1,5,7,8,11,12,15):
            self.bind(REST[self.key]['base'], len(self.tris), 'head')
        elif i == 9:
            self.bind(856,888,'head')
        if i in (0,2):
            self.bind(184,212,'pelvis')
            self.bind(212,240,weight_at(p(0,0,.76),p(0,0,1.13),'pelvis','chest'))
            tabard = self.fabric(p(.15,0,.806),p(.184,0,.651),p(.205,0,.423),'pelvis')
            self.bind(392,400,tabard)
        if i == 1:
            self.bone('pennant','head',p(.111,0,1.746),p(-.399,0,1.79))
            self.bind(670,720,weight_at(p(.111,0,1.746),p(-.399,0,1.79),'head','pennant'))
        if i == 10:
            self.bind(570,598,'chest')
            self.bind(654,682,'chest')
        # Vertical hems are independent of the shoulder mantle and the weapons.
        if self.gait=='float' and i != 17:
            first = 156 if i in (19,20) else 0
            skirt = self.fabric(p(0,0,.94),p(0,0,.56),p(0,0,.06),'pelvis','cape.skirt')
            self.bind(first,first+104,lambda v: 'chest' if v.z>p(0,0,.98).z else skirt(v))
        if i in (19,20,22):
            first = 124 if i == 22 else 0
            self.bind(first,first+156,self.fabric(p(-.14,0,1.457),p(-.35,0,.94),p(-.79,0,.21)))
        if i==3:
            for d, start in ((-1,606),(1,784)):
                a,b,c=self.limb(d,p(-.021,.384*d,1.292),p(-.106,.604*d,.944),p(.066,.65*d,.596),True,False)
                self.bind(start,start+40,a)
                self.bind(start+40,start+80,b)
                self.bind(start+80,start+90,c)
            self.bind(874,954,'pelvis')
            return
        if i==17:
            self.bind(220,248,'head')
            self.bind(2018,2486,'head')
            self.bind(248,1058,self.fabric(p(0,0,.964),p(-.11,0,.55),p(-.41,0,.05)))
            for d, start in ((-1,1058),(1,1538)):
                a,b,c=self.limb(d,p(.022,.213*d,1.356),p(.131,.521*d,1.12),p(.383,.562*d,1.36),True,False)
                self.bind(start,start+40,a)
                self.bind(start+40,start+80,b)
                for finger in range(4):
                    k = start+80+finger*100
                    self.bind(k,k+10,c)
                    self.bind(k+10,k+100,'head')
            return
        if i==15:
            for d,k in ((-1,562),(1,1262)):
                self.bind(k,k+108,'head')
                a,b,c=self.limb(d,p(0,.383*d,1.364),p(.051,.563*d,1.087),p(.371,.493*d,1.01),True,False)
                self.bind(k+108,k+190,a)
                self.bind(k+210,k+238,a)
                self.bind(k+238,k+266,b)
                self.bind(k+266,k+700,c)
            self.bind(1962,2042,'head')
            return
        # hands() emits four closed solids. Keep the elbow cap with the lower
        # segment and the whole weapon, including all jewels, in the palm.
        hand = {0:680,1:720,2:750,5:650,7:686,8:338,9:542,10:692,11:446,12:342,
                13:346,14:396,19:802,20:2464,22:1322,24:2674}[i]
        h,w,x = {1:(.993,.302,.171),2:(.944,.325,.284),9:(1.078,.177,.295),
                 13:(1.169,.519,.321),14:(1.049,.397,.321),19:(1.117,.542,.321),
                 20:(1.051,.54,.321),22:(1.366,.566,.321),24:(.978,.651,.437)}.get(i,(.96,.392,.321))
        for d,suffix in SIDES:
            k = hand + (92 if d>0 else 0)
            a,b,c=self.limb(d,p(0,.24*d,1.314),p(.031,.388*d,1.023),p(x,w*d,h+.071*d),True,False)
            self.bind(k,k+24,a)
            self.bind(k+24,k+68,b)
            self.bind(k+68,k+92,c)
        grips = {0:(864,928,928),1:(904,944,1012),2:(934,1046,1074),5:(834,898,994),
                 7:(870,900,944),8:(522,638,654),9:(726,856,856),10:(876,936,996),11:(630,654,702),
                 12:(822,886,950),13:(530,554,578),14:(580,604,628),19:(986,1106,1130),
                 20:(2648,2788,3068),22:(1506,1674,1714),24:(2858,2956,3236)}
        a,b,c = grips[i]
        first,second = ('hand.L','hand.R') if i in (2,10,11,13,14,24) else ('hand.R','hand.L')
        self.bind(a,b,first)
        if b<c:self.bind(b,c,second)
        if i==1:
            self.bone('cape.banner','hand.R',p(.704,.302,1.578),p(.621,.073,1.509))
            self.bind(936,944,weight_at(p(.704,.302,1.578),p(.65,.073,1.509),'hand.R','cape.banner'))
        if i==13:self.bind(578,778,'head')
        if i==14:
            self.bone('orb','chest',p(.457,0,1.087),p(.457,0,1.22))
            self.bind(628,836,'orb')
        if i==24:
            self.wings((-.111,0,1.37),.746)
            self.bind(1518,1644,'head')
            self.bind(2096,2222,'head')
            train = self.fabric(p(.103,0,.861),p(.141,0,.581),p(.021,0,.101),'pelvis')
            self.bind(2046,2096,train)
            self.bind(2624,2674,train)
        if i in (19,20,22):
            for start, length, d in {19:((602,50,-1),(702,50,1)),20:((1660,50,-1),(2366,50,1)),
                                     22:((1010,80,-1),(1242,80,1))}[i]:
                self.bind(start,start+length,weight_at(p(.02,0,1.36),p(.13,.5*d,.74),'chest','upper_arm'+('.L' if d<0 else '.R')))

    def beast(self):
        i, p = self.kind, self.p
        self.gait = 'trot'
        rat = i != 4
        h = .333 if rat else .516
        self.body(p(-.397,0,h),p(-.03,0,h),p(.259,0,h+.117))
        self.bind(0,48,weight_at(p(-.375,0,h),p(.192,0,h),'pelvis','chest'))
        self.bind(48,138,'head')
        self.bone('jaw','head',p(.51,0,h-.013),p(.815,0,h-.045))
        self.bind(90,114,lambda v: blend('head','jaw', (p(0,0,h+.063).z-v.z)/(.108*self.metres)))
        for d, start in ((-1,138),(1,366 if rat else 348)):
            for front in (False,True):
                x, k = (.233, start+68) if front else (-.397,start)
                a,b,c=self.limb(d,p(x,.183*d,h),p(x+.04*d,.181*d,.186),p(x+.041*d,.19*d,.057),
                                front,True,-1 if front else 1)
                self.bind(k,k+24,a)
                self.bind(k+24,k+48,b)
                self.bind(k+48,k+68,c)
            k=start+136
            self.bind(k,k+(92 if rat else 74),'head')
            if rat:self.bind(k+52,k+68,'jaw')
            else:
                self.bind(k+10,k+40,'chest')
                self.bind(k+40,k+50,'jaw')
        a,b,c=(p(-.53,0,.342),p(-.749,.162,.241),p(-.867,.384,.321)) if rat else (p(-.416,0,.497),p(-.768,0,.591),p(-.98,.159,.925))
        self.bone('tail','pelvis',a,b)
        self.bone('tail.tip','tail',b,c)
        k=594 if rat else 558
        self.bind(k,k+40,'tail')
        self.bind(k+40,684 if rat else 608,'tail.tip')
        if i==18:
            self.bind(684,1152,'head')
            for d,start in ((-1,1152),(1,1444)):
                suffix='.L' if d<0 else '.R'
                extra=self.bone('head'+suffix,'chest',p(.02,.25*d,.406),p(.251,.414*d,.47))
                whisk=self.bone('tail'+suffix,'pelvis',p(-.433,0,.361),p(-.833,.233*d,.355))
                self.bind(start+28,start+118,whisk)
                self.bind(start+118,start+292,extra)
            self.bind(1776,len(self.tris),'head')

    def wings(self,origin,scale):
        for d,start in ((-1,0),(1,214)):
            def at(x,y,z):return self.p(*(V(origin)+V((x,d*y,z))*scale))
            wrist = at(-.123,.906,.858)
            a,b,c=self.limb(d,at(0,.197,.066),wrist,at(-.54,1.78,.379),True,False,names=('wing','wing.tip','wing.claw'))
            self.bind(start,start+48,a)
            self.bind(start+48,start+70,b)
            self.bind(start+70,start+214,weight_at(at(0,.39,.06),wrist,a,b))
            for k in range(4):
                n=start+70+36*k
                self.bind(n+28,n+36,c)

    def serpent(self, start, joint, parent, centre, scale):
        p=self.p
        def at(x,y,z):return p(*(V(centre)+V((x,y,z))*scale))
        self.bone(joint,parent,at(-.117,0,0),at(.285,0,0))
        jaw=joint.replace('head','jaw')
        self.bone(jaw,joint,at(.106,0,-.19),at(.444,0,-.248))
        self.bind(start,start+420,joint)
        self.bind(start+74,start+102,jaw)
        self.bind(start+410,start+420,jaw)

    def drake(self):
        i,p=self.kind,self.p
        self.gait='trot' if i==23 else 'crawl'
        self.bone('pelvis','root',p(-.422,0,.5),p(-.07,0,.56))
        self.bone('chest','pelvis',p(-.07,0,.56),p(.29,0,.7))
        if i==23:
            self.wings((0,0,.936),1.067)
            a=self.bone('neck','chest',p(.294,0,.734),p(.578,0,1.164))
            self.bind(482,610,a)
            self.serpent(610,'head',a,(.867,0,1.584),1.294)
            self.bone('tail','pelvis',p(-.512,0,.622),p(-1.093,.127,.365))
            self.bone('tail.tip','tail',p(-1.093,.127,.365),p(-1.488,.527,.372))
            self.bind(1100,1156,'tail')
            self.bind(1156,1282,'tail.tip')
            for d,start in ((-1,1282),(1,1662)):
                for front in (False,True):
                    x,k=(.451,start+142) if front else (-.451,start)
                    a,b,c=self.limb(d,p(x,.303*d,.708),p(x-.101,.596*d,.444),p(x+.067,.618*d,.148),
                                    front,True,-1 if front else 1)
                    self.bind(k,k+56,a)
                    self.bind(k+56,k+84,b)
                    self.bind(k+84,k+142,c)
            return
        for d, start in ((-1,60),(0,808),(1,1556)):
            suffix = '.L' if d<0 else '.R' if d>0 else ''
            a=self.bone('neck'+suffix,'chest',p(.088,.199*d,.581),p(.383,.394*d,.854))
            b=self.bone('neck.tip'+suffix,a,p(.383,.394*d,.854),p(.014,.731*d,1.201-.141*abs(d)))
            self.bind(start,start+64,a)
            self.bind(start+64,start+328,b)
            self.serpent(start+328,'head'+suffix,b,(.301,.827*d,1.614-.341*abs(d)),.907 if d else 1.24)
        for d,k in ((-1,2304),(1,2542)):
            a,b,c=self.limb(d,p(-.011,.351*d,.624),p(.361,.651*d,.254),p(.684,.554*d,.12),True,True,-1)
            self.bind(k,k+56,a)
            self.bind(k+56,k+84,b)
            self.bind(k+84,k+148,c)
            tail=self.bone('tail'+('.L' if d<0 else '.R'),'pelvis',p(-.422,.21*d,.421),p(-.826,.381*d,.23))
            self.bind(k+148,k+238,tail)

    def regent(self):
        self.gait='float'
        self.body(V((0,0,.895)),V((0,0,1.035)),V((.06,0,1.449)))
        self.append_mesh('Regent')
        robe=self.fabric(V((0,0,.965)),V((-.091,0,.628)),V((-.2,0,.045)),'pelvis','cape.skirt')
        train=self.fabric(V((-.18,0,1.48)),V((-.48,0,.754)),V((-.85,0,.12)))
        self.bind(0,136,lambda v:'chest' if v.z>1 else robe(v))
        self.bind(216,219,train)
        self.bind(255,258,train)
        self.bind(262,390,'head')
        for d,name in ((-1,'RegentLeft'),(1,'RegentRight')):
            k=self.append_mesh(name)
            elbow=V((.083,.433*d,1.249))
            wrist=V((.308,.54*d,1.057))
            a,b,c=self.limb(d,(0,.34*d,1.416),elbow,wrist,True,False)
            # The articulated sleeve is a single loft. Blend adjacent rings,
            # keep the entire shoulder plate and staff rigid.
            seam=weight_at(elbow+V((0,0,.069)),elbow-V((0,0,.08)),a,b)
            cuff=weight_at(wrist+V((0,0,.05)),wrist-V((0,0,.09)),b,c)
            self.bind(k,k+60,lambda v,seam=seam,cuff=cuff:seam(v) if v.z>1.12 else cuff(v))
            self.bind(k+60,k+126,a)
            self.bind(k+126,len(self.tris),c)
        return self
