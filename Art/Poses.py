"""Épreuve d'assemblage des pièces. Reproduit les pivots de FWindStage::Hero
dans un repère à trois axes. Voir ART_DIRECTION.md pour la portée des tests.
blender -b Art/Sillage.blend --python-exit-code 1 -P Art/Poses.py
"""
import bpy
from mathutils import Vector as V, Matrix
from mathutils.bvhtree import BVHTree
from math import pi,radians,sin,cos

def check(i,foot,stride,swing,dodge):
    h,w=(.82,1.12) if i==1 else (1,1)
    cut,wind=sin((1-swing)*pi),sin(swing*2*pi)
    bend=-23 if dodge else -(4*stride+3*cut)
    weapon=(8*cut+bend,-12*wind,3*cut) if i in (2,3) else (bend-21*cut+10*wind-7*foot,-60*wind-15*cut,24*cut)
    def lift(t):
        a=radians(33*t)
        return abs(sin(a))*(.165533 if t>0 else .256733)-.84*h*(1-cos(a))+.045*h*max(0,t)
    pieces=[
        ('body',(0,0,.84*h),(bend,-8*foot-14*cut,2*foot),.037*abs(foot)),
        ('left',(0,-.18*w,.84*h),(33*foot,0,0),lift(foot)),
        ('right',(0,.18*w,.84*h),(-33*foot,0,0),lift(-foot)),
        ('sword',(0,.36*w,1.38*h),weapon,0),
        ('guard',(0,-.36*w,1.38*h),(7*foot-8*cut+bend,12*cut,0),0)]
    contacts=[]
    depths=[]
    for part,o,(pitch,yaw,roll),bob in pieces:
        data=bpy.data.objects[part+str(i)].data
        rot=Matrix.Rotation(radians(yaw),3,'Z')@Matrix.Rotation(-radians(pitch),3,'Y')@Matrix.Rotation(-radians(roll),3,'X')
        pivot=V(o)
        verts=[pivot+rot@(v.co-pivot)+V((0,0,bob)) for v in data.vertices]
        depths.append(min(v.z for v in verts))
        tree=BVHTree.FromPolygons(verts,[tuple(f.vertices) for f in data.polygons],all_triangles=True)
        if part=='body':body=tree
        else:contacts.append(len(tree.overlap(body)))
    return contacts,depths

poses=[(0,0,0,False),(1,1,0,False),(-1,1,0,False),(.5,1,.25,False),
       (0,0,.5,False),(-.5,1,.75,False),(0,0,0,True),(1,1,.5,True),(-1,1,.5,True)]
for i in range(5):
    result=[check(i,*pose) for pose in poses]
    print(i,'minimum contacts',*[min(row[0][j] for row in result) for j in range(4)])
    print(i,'minimum Z',*[round(min(row[1][j] for row in result),3) for j in range(5)])
    for (contacts,depths),pose in zip(result,poses):
        if min(contacts)==0: print('disconnected',pose,contacts)
        assert min(contacts)>0, (i,pose,'disconnected',contacts)
        assert min(depths)>-.0001,(i,pose,'below ground',depths)
        assert abs(min(depths[1],depths[2]))<.0001, (i,pose,'no planted foot',depths)
print(f'OK {len(poses)*5} poses')
