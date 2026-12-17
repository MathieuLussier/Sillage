"""Sillage | Armurerie de l’Abbaye. Blender 5.1, aucun module supplémentaire.
blender -b --factory-startup --python-exit-code 1 -P Art/Forge.py -- --preview
"""
import bpy
from mathutils import Vector as V, Matrix
from math import pi, tau, sin, cos, sqrt
from pathlib import Path
from sys import argv

here = Path(__file__).resolve().parent
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
collection = scene.collection
models, palette = {}, {}

# Colors in sRGB. + suffix marks luminous pigments
silver, edge, steel, mail, dark = '9ab8d6','e2f4ff','526c8f','283955','131f39'
sun, gold, brass, brown = 'fff0ad','f8af3a','b96429','713d28'
leather,boot,oak = '914425','462634','482423'
white,bone,dust='fff3de','e8c99f','b89673'
wine,scarlet,blood,rouge='4d102d','a21937','ef2934','ff5950'
ink,plum,shade='170e24','370f33','522644'
leaf,moss,thistle='205c50','518158','9aba6a'
azure, cyan, ice='0961a8','10d8ef+','adffff++'
fire, flame, inferno='ff5924+','ffd861++','ff2037+'
lilac, amethyst, rune='bc92ee','7843aa','ef74ff+'
skin,flush,beard='ecaa78','cc765b','9d432c'
def tint(c, k):
    raw = c[:6]
    return ''.join(f'{max(0,min(255,int(int(raw[i:i+2],16)*k+.5))):02x}' for i in (0,2,4))+c[6:]
def rgb(c):
    return tuple(int(c[i:i+2],16) for i in (0,2,4))
def material(c):
    if c not in palette:
        m = bpy.data.materials.new(('Halo ' if '+' in c else 'Pigment ')+c)
        linear = tuple(((i/255+.055)/1.055)**2.4 if i>10 else i/3294.6 for i in rgb(c))+(1.,)
        m.diffuse_color = linear
        bsdf=m.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = linear
        bsdf.inputs["Roughness"].default_value = .75
        if '+' in c:
            bsdf.inputs["Emission Color"].default_value = linear
            bsdf.inputs["Emission Strength"].default_value = c.count('+')
        palette[c]=m
    return palette[c]

class Model:
    def __init__(self,name):
        self.name=name
        self.tri=[]

    def face(self,a,b,c,paint):
        if (b-a).cross(c-a).length_squared>1.e-16:
            self.tri.append((a,b,c,paint))
    def finish(self,normalize=False,factors=(1,1,1)):
        self.tri=[(a*V(factors),b*V(factors),c*V(factors),k) for a,b,c,k in self.tri]
        if normalize:
            z=min(p.z for t in self.tri for p in t[:3])
            self.tri=[(a-V((0,0,z)),b-V((0,0,z)),c-V((0,0,z)),k) for a,b,c,k in self.tri]
            extent=max(sqrt(p.x**2+p.y**2) for t in self.tri for p in t[:3])
            self.tri=[(a/extent,b/extent,c/extent,k) for a,b,c,k in self.tri]
        mesh=bpy.data.meshes.new(self.name)
        indices={}
        def idx(v): return indices.setdefault(tuple(v),len(indices))
        faces=[(idx(a),idx(b),idx(c)) for a,b,c,k in self.tri]
        mesh.from_pydata(list(indices),[],faces)
        mesh.update()
        paints={k:i for i,k in enumerate(dict.fromkeys(t[-1] for t in self.tri))}
        for p in paints: mesh.materials.append(material(p))
        for face,t in zip(mesh.polygons,self.tri): face.material_index=paints[t[-1]]
        ob=bpy.data.objects.new(self.name,mesh)
        group='01 / Gardiens'
        if self.name.startswith('foe'):
            idx=int(self.name[3:])
            group='02 / Horde' if idx<15 else '03 / Capitaines' if idx<20 else '04 / Calamites'
        if not bpy.data.collections.get(group): collection.children.link(bpy.data.collections.new(group))
        bpy.data.collections[group].objects.link(ob)
        models[self.name]=self
        self.ob=ob
        print(self.name,len(self.tri),flush=True)

def new(name):
    global M
    M = Model(name)
def paint(c,i):
    return c[i%len(c)] if isinstance(c,(list,tuple)) else c
def pt(o,scale,angle=0): return V(o)+V((cos(angle)*scale,sin(angle)*scale,0))
def point(o,a,x,y=0,z=0): return V(o)+V((x*cos(a)-y*sin(a),x*sin(a)+y*cos(a),z))
def bridge(lo,hi,c):
    for i,x in enumerate(lo):
        j=(i+1)%len(lo)
        M.face(x,lo[j],hi[j],paint(c,i))
        M.face(x,hi[j],hi[i],paint(c,i))
def cap(rim,center,c,top=True):
    for i,x in enumerate(rim):
        y=rim[(i+1)%len(rim)]
        M.face(x if top else y,y if top else x,V(center),paint(c,i))
def lathe(o,size,rows,n=8,yaw=0,phase=0):
    sx,sy,sz=size
    lo=None
    for h,r,c in rows:
        hi=[point(o,yaw,sx*r*cos(a*tau/n+phase),sy*r*sin(a*tau/n+phase),sz*h) for a in range(n)]
        if lo: bridge(lo,hi,c)
        lo=hi
def gem(o,s,c,n=8,a=0,base=None,edge=None):
    lathe(o,s,[(-1,0,None),(-.22,.9,base or c),(.22,1,edge or c),(1,0,c)],n,a)
def box(o,size,c,a=0,roof=None):
    lathe(o,(size[0]*1.41421356,size[1]*1.41421356,size[2]),[(-.5,0,None),(-.5,.5,c),(.5,.5,c),(.5,0,roof or c)],4,a,pi/4)
def rod(p,q,r,c,n=6,r2=None,closed=True):
    p,q=V(p),V(q)
    axis=(q-p).normalized()
    if axis.length<.1:return
    right=axis.orthogonal().normalized()
    up=axis.cross(right)
    dirs=[right*cos(i*tau/n)+up*sin(i*tau/n) for i in range(n)]
    lo=[p+d*r for d in dirs]
    hi=[q+d*(r if r2 is None else r2) for d in dirs]
    bridge(lo,hi,c)
    if closed:
        cap(lo,p,c,False)
        cap(hi,q,c)
def ring(o,r,w,c,n=12,sides=4,tilt=0,axis=0,start=0,end=tau):
    rot=Matrix.Rotation(axis,3,'Z') @ Matrix.Rotation(tilt,3,'Y')
    prev=None
    for i in range(n+1):
        t=start+(end-start)*i/n
        row=[V(o)+rot@V(((r+w*cos(a*tau/sides))*cos(t),(r+w*cos(a*tau/sides))*sin(t),-w*sin(a*tau/sides))) for a in range(sides)]
        if prev: bridge(prev,row,c)
        if end-start<tau-.001:
            if i in (0,n): cap(row,sum(row,V())/sides,c,i==n)
        prev=row
def fold(pts,crease,c,depth=.05,base=None):
    rim=[V(p) for p in pts]
    # Clockwise flight plans are reversed for Blender.
    if sum(v.cross(rim[(i+1)%len(rim)]).z for i,v in enumerate(rim))<0: rim.reverse()
    cap(rim,crease,c)
    cap(rim,sum(rim,V())/len(rim)-V((0,0,depth)),base or paint(c,0),False)
def blade(p,q,w,h,c,bias=.36,sweep=0,base=None):
    p,q=V(p),V(q)
    d=q-p
    side=V((-d.y,d.x,0)).normalized()
    center=p+d*bias+side*sweep
    fold([p,center-side*w,q,center+side*w],center+V((0,0,h)),c,h,base)
def export():
    path=here/'Fleet.txt'
    tmp=path.with_suffix('.tmp')
    with tmp.open('w',encoding='ascii',newline='\n') as f:
        for name,m in models.items():
            f.write(f'mesh {name}\n')
            for a,b,c,k in m.tri:
                f.write(' '.join(f'{v:.6f}' for p in (a,b,c) for v in p)+' %i %i %i %i\n'%(*rgb(k),k.count('+')))
    if '--dry' in argv:
        equal=tmp.read_text(encoding='ascii')==path.read_text(encoding='ascii')
        tmp.unlink()
        assert equal,'Mesh export differs from Art/Fleet.txt'
        print('Export: identical')
    else:
        tmp.replace(path)
    print(f'{len(models)} models • {sum(len(m.tri) for m in models.values())} triangles')

def mix(c):
    return [tint(c,k) for k in (1,.92,.87,1.04,.95,1.02)]

def section(o,size,rows,n=8,a=0):
    lathe(o,(size[0],size[1],1),rows,n,a,pi/n)

def oval(o,s,c,n=8,yaw=0):
    lathe(o,s,[(-1,0,None),(-.51,.875,tint(c,.77)),(.14,1,c),(.75,.78,mix(c)),(1,0,c)],n,yaw,pi/n)
def turn(start,o,rot):
    o=V(o)
    for i in range(start,len(M.tri)):
        a,b,c,p=M.tri[i]
        M.tri[i]=(o+rot@(a-o),o+rot@(b-o),o+rot@(c-o),p)
def spike(path,c,n=5):
    for i,(x,y,z,r) in enumerate(path[:-1]):
        a,b,d,r2=path[i+1]
        rod((x,y,z),(a,b,d),r,paint(c,i),n,r2)
        if r2:gem((a,b,d),(r2*1.12,r2*1.12,r2*1.12),paint(c,i),n)

def panel(rim,apex,c,depth=.024):
    # Vertices drawn from the front. Normals towards the muzzle (+X).
    p=[V(a) for a in rim]
    if sum(v.cross(p[(i+1)%len(p)]).x for i,v in enumerate(p))<0:p.reverse()
    cap(p,apex,c)
    cap(p,sum(p,V())/len(p)-V((depth,0,0)),paint(c,0),False)

def cape(c=scarlet,trim=gold,h=1,spread=1):
    # Sculpted cloth folds, asymmetric forked hem
    last=None
    for z,x,w,tinting in [(1.457,-.141,.347,brass),(1.32,-.242,.343,c),(.992,-.323,.334,c),(.61,-.482,.442,c),(.406,-.612,.477,c),(.377,-.647,.48,trim),(.292,-.715,.502,c)]:
        row=[]
        for j in range(13):
            u=(j-6)/6
            flow=(1.457-z)*h
            a=(x+.141)*h-.141+u*u*.16+.034*cos(j*pi)+flow*.075*sin(6*u)
            y=w*u*spread+.058*sin(flow*5)*flow
            f=(1.457-flow)+flow**3*(.078*cos(j*1.1)+.053*u*u-.044*(j%2))
            row.append(V((a,y,f)))
        if last: bridge(last,row,[tint(tinting,.74),tinting])
        last=row

def leg(d,armor=silver,cloth=mail,metal=gold):
    y=.18*d
    a=len(M.tri)
    rod((0,y,.854),(.053,y,.453),.142,cloth,8,.104)
    section((0,y,.122),(.137,.127),[(-.033,0,None),(-.02,.917,dark),(.167,1.031,armor),(.285,1.12,armor),(.323,1.171,metal),(.36,1.2,steel),(.374,0,mail)])
    oval((.069,y,.484),(.134,.132,.123),armor,7)
    gem((.186,y,.481),(.042,.105,.118),mix(steel),5,edge=metal)
    section((.046,y,0),(.223,.137),[(0,0,None),(0,1,dark),(.046,1,boot),(.074,1.024,steel),(.165,.859,mix(armor)),(.204,.621,armor),(.214,0,steel)])
    for i in range(2):
        box((.154+i*.054,y,.146-.021*i),(.045,.221-.031*i,.041),steel,roof=armor)
    box((.119,y,.292),(.036,.051,.221),armor,roof=metal)
    turn(a,(0,y,0),Matrix.Rotation(.132*d,3,'Z'))

def harness(armor=silver,cloth=azure,metal=gold):
    section((0,0,0),(.244,.326),[(.667,0,None),(.681,.983,mail),(.728,1.018,metal),(.829,.91,mix(armor)),(.995,.767,steel),(1.252,1.06,mix(armor)),(1.355,1.077,armor),(1.458,.774,edge),(1.487,0,steel)])
    section((0,0,.934),(.219,.289),[(-.077,0,None),(-.067,1,dark),(-.041,1.027,metal),(.052,1.023,boot),(.071,1.055,metal),(.083,0,mail)])
    panel([(.216,-.117,.909),(.216,.117,.909),(.267,.141,.579),(.267,0,.438),(.267,-.141,.579)],(.276,0,.754),[metal,cloth,cloth,cloth,cloth])
    panel([(.283,-.043,.751),(.283,0,.841),(.283,.043,.751),(.283,0,.553)],(.3,0,.751),metal)
    for d in (-1,1):
        panel([(.127,d*.184,.912),(.071,d*.286,.881),(.133,d*.322,.649),(.199,d*.216,.581)],(.236,d*.236,.72),[armor,steel,metal,armor])
        rod((.174,d*.249,1.361),(.249,d*.012,1.135),.034,metal,5)
        gem((.186,d*.231,1.356),(.056,.072,.074),metal,7)
    gem((.215,0,.937),(.058,.107,.088),metal,6)
    gem((.261,0,.938),(.031,.051,.055),cloth,6)
    gem((.257,0,1.249),(.047,.092,.126),metal,6)
    gem((.297,0,1.256),(.037,.044,.071),cyan,6)
    oval((0,0,1.463),(.224,.269,.114),cloth)

def arm(d,armor=silver,metal=gold):
    y=.364*d
    elbow=(.108,.453*d,1.072)
    hand=V((.357,.493*d,1.014))
    rod((0,y,1.389),elbow,.14,mail,7,.105)
    oval(elbow,(.127,.136,.146),steel,7)
    rod(elbow,hand,.135,armor,7,.09)
    rod(V(elbow).lerp(hand,.26),V(elbow).lerp(hand,.354),.134,metal,7,.127)
    oval(hand,(.112,.093,.094),boot,7)
    for i in range(3):
        oval(hand+V((.069,.039*d,.049-i*.046)),(.04,.059,.032),armor,5)
    section((0,.379*d,1.34),(.226,.212),[(-.142,0,None),(-.119,1,mail),(-.075,1,metal),(.061,.824,steel),(.106,0,steel)])
    section((0,.358*d,1.415),(.254,.223),[(-.048,0,None),(-.039,1,steel),(.018,1.018,metal),(.146,.782,mix(armor)),(.196,.43,edge),(.209,0,armor)])
    gem((0,.563*d,1.488),(.096,.054,.084),metal,6)
    return hand

def helmet(c=silver,metal=gold,plume=blood):
    section((.021,0,1.731),(.251,.242),[(-.223,0,None),(-.204,.734,steel),(-.086,.965,c),(.123,1,mix(c)),(.201,.812,c),(.283,.408,edge),(.3,0,c)],10)
    section((.021,0,1.731),(.257,.248),[(-.034,0,None),(-.032,1,mail),(.073,1,dark),(.092,1.01,metal),(.103,0,steel)],10)
    for d in (-1,1):
        box((.279,.091*d,1.753),(.025,.119,.018),cyan,-d*.217)
        panel([(.291,0,1.802),(.206,.18*d,1.831),(.124,.232*d,1.89),(.279,0,1.936)],(.26,.084*d,1.867),[c,steel,edge,c])
        panel([(.306,0,1.716),(.165,.203*d,1.686),(.099,.191*d,1.564),(.249,0,1.445)],(.258,.115*d,1.609),[steel,c,steel,c])
        for j in range(3):
            rod((.286-j*.019,d*(.047+j*.036),1.678),(.272-j*.023,d*(.046+j*.039),1.534+.026*j),.011,dark,5)
        gem((.102,.233*d,1.749),(.071,.04,.081),metal,8)
    rod((.279,0,1.891),(.324,0,1.699),.033,metal,5,.023)
    rod((.324,0,1.699),(.245,0,1.452),.021,metal,5,.013)
    for i in range(5):
        a=i*pi/5
        rod((.02+.242*cos(a),0,1.774+.268*sin(a)),(.02+.242*cos(a+pi/5),0,1.774+.268*sin(a+pi/5)),.035,metal,5)
    if plume:
        spike([(.067,0,2.001,.06),(.068,0,2.124,.073),(-.177,.01,2.213,.094),(-.341,.029,2.159,.083),(-.514,.057,1.968,0)],plume)
        for j in range(3):
            spike([(.021,.041*j-.041,2.037,.049),(-.134,.057*j-.057,2.147,.087),(-.338,.069*j-.063,2.046,.074),(-.381-.084*j,.077*j-.084,1.776+.04*j,0)],[scarlet,plume,tint(plume,.79)],5)

def longsword(p,metal=gold,c=edge):
    axis=V((.816,.156,.557)).normalized()
    across=V((-.42,.789,.342))
    across=(across-axis*axis.dot(across)).normalized()
    normal=axis.cross(across)
    def P(t,a=0,b=0):return V(p)+axis*t+across*a+normal*b
    rod(P(-.291),P(.247),.039,boot,8)
    gem(P(-.271),(.081,.081,.082),metal,7,edge=brass)
    rod(P(.174,-.252),P(.174,.252),.051,metal,6)
    for d in (-1,1):
        rod(P(.174,.225*d),P(.231,.319*d),.056,metal,5,.022)
    gem(P(.196),(.083,.088,.084),metal,6)
    gem(P(.19,0,.073),(.047,.053,.04),cyan,6)
    prev=None
    for t,w,m in [(.22,.088,metal),(.361,.121,metal),(.478,.093,c),(1.267,.062,c),(1.511,0,c)]:
        row=[P(t,w),P(t,0,w*.419),P(t,-w),P(t,0,-w*.419)]
        if prev:bridge(prev,row,[m,silver,edge,white])
        prev=row
    for sign in (-1,1):
        color=cyan if c==edge else flame
        rod(P(.341,0,.059*sign),P(1.383,0,.021*sign),.022,color,5,.004)
        gem(P(.349,0,.056*sign),(.046,.046,.067),color,5)

def shield(p,c=azure,metal=gold):
    a=len(M.tri)
    o=V(p)+V((.105,-.035,.061))
    for s,x,col in [(1,0,metal),(.885,.052,c)]:
        rim=[o+V((x,s*y,s*z)) for y,z in [(-.342,.283),(-.201,.368),(0,.441),(.201,.368),(.342,.283),(.291,-.134),(.19,-.341),(0,-.52),(-.19,-.341),(-.291,-.134)]]
        panel(rim,o+V((x+.096,0,0)),mix(col),.094)
        if s<1:
            for v in rim:gem(v,(.026,.026,.026),metal,5)
    for d in (-1,1):
        panel([o+V((.155,.01*d,.04)),o+V((.111,.238*d,.212)),o+V((.096,.185*d,.049)),o+V((.155,.008*d,-.066))],o+V((.16,.099*d,.064)),[white,sun,metal,white])
    panel([o+V((.127,0,.329)),o+V((.158,.074,.031)),o+V((.108,0,-.354)),o+V((.158,-.074,.031))],o+V((.194,0,.016)),[sun,metal,gold,sun])
    gem(o+V((.19,0,.025)),(.037,.053,.067),cyan,6)
    turn(a,o,Matrix.Rotation(-.736,3,'Z')@Matrix.Rotation(-.243,3,'Y'))

def knight(part):
    if part=='body':
        cape(scarlet,gold)
        harness()
        helmet()
    elif part in ('left','right'):leg(-1 if part=='left' else 1)
    elif part=='sword':longsword(arm(1))
    elif part=='guard':shield(arm(-1))


parts=('body','left','right','sword','guard')
def assemble(heroes,horde):
    for i,hero in enumerate(heroes):
        for part in parts:
            new(part+str(i))
            hero(part)
            M.finish(False,(1,1.12,.82) if i==1 else (1,1,1))
            M.ob.location=(0,4.3*(i-2),0)
    for i,foe in enumerate(horde):
        new('foe'+str(i))
        foe()
        M.finish(True)
        M.ob.location=(-3.2*(1+i//5),4.3*(i%5-2),0)

def scene_setup():
    scene.world=bpy.data.worlds.new('Crépuscule')
    scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.1,.154,.245,1)
    for name,energy,color,rot in [('Jour',2.3,(1,.911,.799),(.55,.62,.2)),('Flambeau',1.8,(1,.642,.345),(-.29,-1.84,.46)),('Neige',.7,(.72,.9,1),(-.914,.46,.33))]:
        sun=bpy.data.lights.new(name,'SUN')
        sun.energy=energy
        sun.color=color
        sun.angle=.18
        ob=bpy.data.objects.new(name,sun)
        collection.objects.link(ob)
        ob.rotation_euler=rot
        ob.location=(7,-8,11)
    cam=bpy.data.cameras.new('Abbaye')
    cam.type='ORTHO'
    cam.ortho_scale=23
    ob=bpy.data.objects.new('Étude',cam)
    collection.objects.link(ob)
    scene.camera=ob
    ob.location=(13,0,20)
    ob.rotation_euler=(V((-8,0,1))-ob.location).to_track_quat('-Z','Y').to_euler()
    scene.render.engine='CYCLES'
    scene.cycles.samples=6
    scene.cycles.use_denoising=False
    scene.view_settings.view_transform='Standard'
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.region_3d.view_distance=13
            area.spaces.active.region_3d.view_location=(-8,0,0)
            area.spaces.active.region_3d.view_rotation=ob.rotation_euler.to_quaternion()
    bpy.context.preferences.filepaths.save_version=0
    if '--dry' not in argv:bpy.ops.wm.save_as_mainfile(filepath=str(here/'Sillage.blend'))

def preview(indices,title,cols,cell,angle=.49,yaw=-.55):
    out=here.parent/'Local'/'Frames'
    out.mkdir(exist_ok=True,parents=True)
    rows=(len(indices)+cols-1)//cols
    for m in models.values():m.ob.hide_render=True
    cam=scene.camera
    cam.location=(20*cos(angle),0,20*sin(angle))
    cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=max(rows,cols)*3.02
    scene.render.resolution_x=cell*cols
    scene.render.resolution_y=cell*rows
    for i,index in enumerate(indices):
        names=['foe'+str(index)] if isinstance(index,int) else [part+str(index) for part in parts]
        camera_axes=cam.rotation_euler.to_quaternion()
        # Fit the actual projected silhouette, including extended weapons.
        proj=camera_axes.inverted().to_matrix()@Matrix.Rotation(yaw,3,'Z')
        screen=[proj@v.co for name in names for v in models[name].ob.data.vertices]
        xmin,xmax=min(v.x for v in screen),max(v.x for v in screen)
        ymin,ymax=min(v.y for v in screen),max(v.y for v in screen)
        scale=2.654/max(xmax-xmin,ymax-ymin)
        dx=(i%cols-(cols-1)/2)*3.02-.5*(xmin+xmax)*scale
        dy=((rows-1)/2-i//cols)*3.02-.5*(ymin+ymax)*scale
        for name in names:
            ob=models[name].ob
            ob.hide_render=False
            ob.rotation_euler[2]=yaw
            ob.scale=(scale,)*3
            ob.location=camera_axes@V((dx,dy,0))
    scene.render.filepath=str(out/(title+'.png'))
    bpy.ops.render.render(write_still=True)

if __name__=='__main__':
    for path in ['Gardiens.py','Horde.py','Calamites.py']:
        exec(compile((here/path).read_text(encoding='utf-8'),path,'exec'))
    assemble(heroes,horde+giants)
    export()
    scene_setup()
    if '--company' in argv:
        preview(['5','6','7','8'],'company',4,292,.24,.51)
    if '--preview' in argv:
        preview([str(i) for i in range(5)],'gardiens',5,360,.565,.621)
        preview([str(i) for i in range(5)],'gardiens2',5,340,.986,.81)
        preview(list(range(15)),'horde',5,274,.543,.694)
        preview(list(range(15,25)),'calamites',5,325,.543,.694)
        preview([str(i) for i in range(5)],'hero_menu',5,348,.055,.095)
        preview([str(i) for i in range(5)],'hero_battle',5,319,.967,2.793)
        preview(list(range(15,25)),'boss_battle',5,274,.967,.286)
