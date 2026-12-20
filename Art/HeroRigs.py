"""Historical reconstitution of the original heroes in Local/A16 only.

blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/HeroRigs.py -- --study 8 0
Use Tools/Motion.ps1 -FromBlender -HeroesOnly for the game.
Coordinates are in metres, +X forward, +Y right, Z up. Keep original winding.
"""
from pathlib import Path
import sys
import bpy
from mathutils import Vector as V, Matrix
from math import pi
from functools import wraps

ART=Path(__file__).resolve().parent
sys.path.insert(0,str(ART))
from HeroActions import animate, check_poses
import HeroFinish
OUT=ART.parent/'Local'/'A16'/'HeroAudit'
OUT.mkdir(parents=True,exist_ok=True)
forge={'__file__':str(ART/'Forge.py'),'__name__':'ForgeHero'}
for src in ('Forge.py','Gardiens.py'):
    exec(compile((ART/src).read_text(encoding='utf-8'),str(ART/src),'exec'),forge)
scene=bpy.context.scene
scene.render.fps=30
scene.render.fps_base=1
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=1

# Mark the original generator's primitives while it draws. No triangle indices
# or proximity guesses across unrelated islands (e.g. beard and chest).
stack=[]
charts=[]
meta=[]
class Chart:
    def __init__(self,kind):
        self.kind=kind
        self.rows=[]
        self.length=0
        self.seam=None
        self.width=0
    def append(self,lo,hi,n):
        # Cumulative distances follow folds and flared frusta. The return wall
        # of the sculpted cape closes behind the pleats as a separate island.
        span=[(q-p).length for p,q in zip(lo,hi)]
        l=self.length
        self.length+=sum(span)/n
        mid=[(p+q)*.5 for p,q in zip(lo,hi)]
        if self.seam==None:
            self.seam=0 if self.kind=='cape' else min(range(n),key=lambda i:mid[i].x)
        u=[0.]
        for k in range(n):
            i=(self.seam+k)%n
            u.append(u[-1]+(mid[(i+1)%n]-mid[i]).length)
        self.width=max(self.width,u[n-(self.kind=='cape')])
        self.rows.append((u,l,self.length))
        return len(self.rows)-1
    def corner(self,row,i,d,j):
        u,lo,hi=self.rows[row]
        n=len(u)-1
        k=(i-self.seam)%n
        if self.kind=='cape' and k==n-1:
            x=(1-d)*self.width
        else:
            # The first and last samples are never shared across the seam.
            x=u[k+d]/u[n-(self.kind=='cape')]*self.width
        y=(hi if j else lo)
        scale=.96/max(self.width,self.length)
        return (.5+(x-.5*self.width)*scale,.5+(y-.5*self.length)*scale)

def planar(points):
    # One material-space island per complete cap, including decorated panels.
    a=points[0]
    u=max((p-a for p in points),key=lambda v:v.length_squared).normalized()
    v=max((u.cross(p-a) for p in points),key=lambda v:v.length_squared).normalized().cross(u)
    xy=[(p.dot(u),p.dot(v)) for p in points]
    xmin,ymin=map(min,zip(*xy))
    xmax,ymax=map(max,zip(*xy))
    k=.96/max(xmax-xmin,ymax-ymin)
    return {tuple(p):(.5+k*(x-(xmin+xmax)/2),.5+k*(y-(ymin+ymax)/2)) for p,(x,y) in zip(points,xy)}

def tag(fn):
    original=forge[fn]
    @wraps(original)
    def labeled(*args,**kwargs):
        chart=fn in {'lathe','rod','cape','ring','longsword'}
        if chart:charts.append(Chart(fn))
        stack.append((fn,args))
        try:return original(*args,**kwargs)
        finally:
            stack.pop()
            if chart:charts.pop()
    forge[fn]=labeled
for fn in ('arm','leg','harness','helmet','hood','section','oval','gem','box',
           'cape','lathe','rod','ring','spike','panel','longsword','shield','axe','bow','pole'):
    tag(fn)

def record(start,coords):
    tri=forge['M'].tri
    assert len(meta)==start
    for a,b,c,k in tri[start:]:
        meta.append((tuple(stack),[coords[tuple(p)] for p in (a,b,c)]))

def cap(rim,center,c,top=True):
    start=len(forge['M'].tri)
    original_cap(rim,center,c,top)
    if len(forge['M'].tri)>start:record(start,planar([*rim,V(center)]))
original_cap=forge['cap']
forge['cap']=cap

def bridge(lo,hi,c):
    tri=forge['M'].tri
    start=len(tri)
    original_bridge(lo,hi,c)
    if not len(tri)>start:return
    n=len(lo)
    if len(set(map(tuple,lo)))==1 or len(set(map(tuple,hi)))==1:
        record(start,planar([*lo,*hi]))
        return
    assert len(tri)==start+2*n,(stack[0][0],start,len(tri))
    chart=charts[-1]
    row=chart.append(lo,hi,n)
    for i in range(n):
        for corners in (((0,0),(1,0),(1,1)),((0,0),(1,1),(0,1))):
            meta.append((tuple(stack),[(chart,row,i,d,j) for d,j in corners]))
original_bridge=forge['bridge']
forge['bridge']=bridge

def anatomy(index):
    w,h=(1.12,.82) if index==1 else (1.,1.)
    def p(x,y,z):return V((x,y*w,z*h))
    joints={}
    def add(name,parent,head,tail):
        joints[name]=(parent,head,tail)
    add('root',None,p(0,0,0),p(.22,0,0))
    add('pelvis','root',p(0,0,.854),p(0,0,1.01))
    add('chest','pelvis',p(0,0,1.01),p(0,0,1.465))
    add('head','chest',p(0,0,1.465),p(.035,0,1.946))
    height=(1,.725,1.033,1.067,1.023,.86,1,.97,.96)[index]
    def cloth(x,z):
        return p((x+.141)*height-.141,0,1.457-(1.457-z)*height)
    knots=[cloth(-.141,1.457),cloth(-.323,.992),cloth(-.482,.61),cloth(-.715,.292)]
    parent='chest'
    for n in range(3):
        add('cape'+str(n),parent,knots[n],knots[n+1])
        parent='cape'+str(n)
    for sign,s in ((-1,'.L'),(1,'.R')):
        # Forge rotates the entire boot, including the knee caps, about +Z.
        def legpoint(x,z):
            q=Matrix.Rotation(.132*sign,3,'Z')@V((x,0,z))
            return p(q.x,.18*sign+q.y,z)
        ankle=legpoint(0,.148)
        knee=legpoint(.053,.453)
        add('thigh'+s,'pelvis',legpoint(0,.854),knee)
        add('shin'+s,'thigh'+s,knee,ankle)
        add('foot'+s,'shin'+s,ankle,legpoint(.24,.076))
        shoulder=p(0,sign*.364,1.389)
        elbow=p(.108,sign*.453,1.072)
        hand=p(.357,sign*.493,1.014)
        add('clavicle'+s,'chest',p(0,sign*.148,1.39),shoulder)
        add('upper_arm'+s,'clavicle'+s,shoulder,elbow)
        add('forearm'+s,'upper_arm'+s,elbow,hand)
        add('hand'+s,'forearm'+s,hand,p(.441,sign*.531,1.014))
        add('weapon'+s,'hand'+s,hand,hand+p(0,0,.16))
    return joints

def build_armature(index,collection,origin):
    data=bpy.data.armatures.new('Guardian'+str(index))
    rig=bpy.data.objects.new('hero'+str(index),data)
    collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    rig.location=origin
    rig.show_in_front=True
    data.display_type='STICK'
    bpy.ops.object.mode_set(mode='EDIT')
    for name,(parent,head,tail) in anatomy(index).items():
        b=data.edit_bones.new(name)
        b.head=head
        b.tail=tail
        if parent:b.parent=data.edit_bones[parent]
        b.use_deform=name!='root'
    bpy.ops.object.mode_set(mode='OBJECT')
    rig.select_set(False)
    return rig

def blend(a,b,t):
    t=min(1,max(0,t))
    return {a:1-t,b:t} if 0<t<1 else {a if t<=0 else b:1.}

def bind(index,part,co,trace,rig):
    top,args=trace[0]
    sub,params=trace[1] if len(trace)>1 else ('',())
    s='.L' if part in ('left','guard') else '.R'
    def rigid(name):return {name:1.}
    if top=='leg':
        if sub=='rod':return rigid('thigh'+s)
        if (sub=='section' and args_z(params)==0) or (sub=='box' and args_z(params)<.2):
            return rigid('foot'+s)
        return rigid('shin'+s)
    if part in {'sword','guard'} and (co-rig.data.bones['hand'+s].head_local).length < 1e-6:
        return rigid('hand'+s)
    if top=='arm':
        if (co-rig.data.bones['forearm'+s].head_local).length < 1e-6:return blend('upper_arm'+s,'forearm'+s,.5)
        if sub=='rod':return rigid(('upper_arm' if params[0][0]==0 else 'forearm')+s)
        if sub=='oval':
            if params[0][0]<.2:return rigid('forearm'+s)
            return rigid('hand'+s)
        # Each pauldron moves with the clavicle while the arm pivots within.
        return rigid('clavicle'+s)
    if part in {'sword','guard'}:
        if top in {'spike','rod'}:
            root=args[0][0] if top=='spike' else args[0]
            if index in (1,4,8) and abs(root[0])<.15 and 1.39<root[2]<1.56:
                return rigid('clavicle'+s)
        return rigid('weapon'+s)
    if top=='cape':
        bones=rig.data.bones
        z=co.z
        anchor=[bones['cape'+str(j)].head_local.z for j in range(3)]
        if z>=anchor[0]-.0001:return rigid('chest')
        # Cloth starts at fixed collar. Blend the two hinges at each fold.
        if z>anchor[1]:
            return blend('cape0','cape1',.5*(anchor[0]-z)/(anchor[0]-anchor[1]))
        if z>anchor[2]:
            t=(anchor[1]-z)/(anchor[1]-anchor[2])
            return blend('cape0','cape1',.5+t) if t<.5 else blend('cape1','cape2',t-.5)
        end=bones['cape2'].tail_local.z
        return blend('cape1','cape2',.5+(anchor[2]-z)/(anchor[2]-end))
    if top=='harness':
        if sub=='section' and args_z(params)==0:
            z=co.z/(.82 if index==1 else 1.)
            return blend('pelvis','chest',(z-.83)/.38)
        if sub in ('panel','section') or (sub=='gem' and args_z(params)<1.1):
            return rigid('pelvis')
        return rigid('chest')
    if top in ('helmet','hood'):return rigid('head')
    if index==2:return rigid('chest') # Quiver, including arrowheads.
    if index==1:return rigid('head') # Braids, beard and headdress.
    if top=='section':return rigid('pelvis') # Mage overskirt.
    base=args[0][0] if top=='spike' else args[0]
    return rigid('head' if base[2]>1.54 else 'chest')

def args_z(args):return args[0][2]

def skin(index,part,obj,rig):
    mesh=obj.data
    assert len(meta)==len(mesh.polygons)
    layer=mesh.uv_layers.new(name='Brush')
    by_index={}
    for poly,(trace,coords) in zip(mesh.polygons,meta):
        for loop,vid,uv in zip(poly.loop_indices,poly.vertices,coords):
            u,v=uv if len(uv)==2 else uv[0].corner(*uv[1:])
            assert 0<=u<=1 and 0<=v<=1
            layer.data[loop].uv=(u,v)
            weights=bind(index,part,mesh.vertices[vid].co,trace,rig)
            previous=by_index.setdefault(vid,weights)
            assert previous==weights, (obj.name,vid,previous,weights)
        a,b,c=[layer.data[loop].uv for loop in poly.loop_indices]
        assert abs((a-b).cross(c-b))>1.e-7,(obj.name,poly.index,'collapsed UV')
    assert len(by_index)==len(mesh.vertices)
    groups={}
    for v,weights in by_index.items():
        for name,weight in weights.items():
            if name not in groups:
                assert name in rig.data.bones
                groups[name]=obj.vertex_groups.new(name=name)
            groups[name].add([v],weight,'REPLACE')
    obj.parent=rig
    obj.location=(0,0,0)
    mod=obj.modifiers.new('Guardian','ARMATURE')
    mod.object=rig
    mod.use_deform_preserve_volume=False
    meta.clear()

def original():
    truth={}
    for line in (ART/'Fleet.txt').read_text(encoding='ascii').splitlines():
        if line.startswith('mesh '):
            key=line.split()[1]
            truth[key]=[]
        else:truth[key].append(line)
    return truth

def assemble(index,origin,truth,study):
    collection=bpy.data.collections.new(f'{index:02} / '+forge['heroes'][index].__name__)
    scene.collection.children.link(collection)
    rig=build_armature(index,collection,origin)
    objects=[]
    for part in forge['parts']:
        name=part+str(index)
        forge['new'](name)
        forge['heroes'][index](part)
        model=forge['M']
        model.finish(False,(1,1.12,.82) if index==1 else (1,1,1))
        assert truth[name]==[' '.join(f'{v:.6f}' for p in (a,b,c) for v in p)+' %i %i %i %i'%(*forge['rgb'](k),k.count('+')) for a,b,c,k in model.tri],name
        obj=model.ob
        for source in list(obj.users_collection):source.objects.unlink(obj)
        collection.objects.link(obj)
        HeroFinish.apply(index,part,obj.data,meta,model.tri,forge['material'])
        skin(index,part,obj,rig)
        objects.append(obj)
    bpy.context.view_layer.update()
    actions=animate(index,rig,objects)
    check_poses(index,rig,objects,actions,OUT)
    if '--interop' in sys.argv:
        import MotionExport
        MotionExport.export('hero'+str(index),rig,objects,actions,project=OUT)
    rig.animation_data_create().action=actions['idle']
    scene.frame_set(1)
    return rig,objects

def main():
    study='--study' in sys.argv
    if not study:raise SystemExit('Archive. Utiliser --study avec les indices des héros.')
    ids=[int(v) for v in sys.argv[sys.argv.index('--study')+1:] if v.isdigit()] if study else list(range(9))
    truth=original()
    for j,index in enumerate(ids):
        assemble(index,((j//3-1)*4,(j%3-1)*4,0),truth,study)
    bpy.context.preferences.filepaths.save_version=0
    scene.frame_start=1
    scene.frame_end=91
    scene.frame_set(1)
    scene.view_settings.view_transform='Standard'
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
            area.spaces.active.region_3d.view_distance=13
            area.spaces.active.region_3d.view_location=(0,0,1)
            area.spaces.active.region_3d.view_rotation=V((-8,6,-6)).to_track_quat('-Z','Y')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Study.blend'),compress=True)
if __name__=='__main__':main()
