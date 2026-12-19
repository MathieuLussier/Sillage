"""Sillage • Blender 5.1. Raw shard studies and Fleet-compatible face stream."""
from pathlib import Path
from math import radians
import sys

import bpy
import bmesh
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
out = root / 'Local' / 'Amber'
out.mkdir(exist_ok=True, parents=True)
selected = int(sys.argv[sys.argv.index('--')+1]) if '--' in sys.argv else 1
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
palette = ('FFF0B0', 'FFD56A', 'E8AC32', 'B87316', '79400D')
materials = []
for color in palette:
    mat = bpy.data.materials.new('#'+color)
    mat.diffuse_color = (*[(v/255/12.92 if v<=10 else ((v/255+.055)/1.055)**2.4)
                           for v in bytes.fromhex(color)], 1)
    materials.append(mat)

# The tip, two fracture lines and the small bevel do not share a common axis.
# Rings progress around the stone from its left edge towards the near ridge.
def stone(kind):
    waist = [(-.024,-.213,.065),(-.147,-.030,-.014),(-.109,.107,.035),
             (.003,.211,.094),(.146,.019,.126),(.106,-.154,.20)]
    toe = [(-.025,-.163,-.325),(-.084,-.091,-.401),(-.049,.031,-.316),
           (.013,.079,-.349),(.079,-.014,-.294),(.065,-.131,-.302)]
    crown = [(-.018,.045,.491),(-.057,.086,.448),(-.041,.148,.487),
             (.006,.178,.443),(.057,.115,.425),(.029,.051,.477)]
    points = [(-.025,-.119,-.605),*toe,*waist,*crown,(.017,.162,.605)]
    if kind==2:  # tall splinter with a higher fracture
        points = [(x*.87,y*.78-.15*z,z+.105*(7<=i<=12)) for i,(x,y,z) in enumerate(points)]
    if kind==3:  # broken shoulder, reversed cleavage
        points = [(x*1.1,-y*1.22,z-.12*(i in (7,8,12))) for i,(x,y,z) in enumerate(points)]
        points[-1] = (.032,-.116,.605)
    centre = Vector([(min(a)+max(a))*.5 for a in zip(*points)])
    verts = [Vector(p)-centre for p in points]
    faces,swatches = [],[]
    def face(indices,color):
        faces.append(indices)
        swatches.append(color)
    for i in range(6):
        j=(i+1)%6
        face((0,1+i,1+j),[2,3,2,2,3,1][i])
        # Long planes keep one colour across a triangulation diagonal.
        face((1+i,7+i,7+j,1+j),[2,3,4,3,2,3][i])
        face((7+i,13+i,13+j,7+j),[1,0,2,1,2,3][i])
        face((13+i,19,13+j),[0,0,1,2,0,1][i])
    mesh=bpy.data.meshes.new('Amber%d'%kind)
    mesh.from_pydata(verts,[],faces)
    for m in materials:
        mesh.materials.append(m)
    for f,c in zip(mesh.polygons,swatches):
        f.material_index=c
        f.use_smooth=False
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='FIXED')
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
    assert bm.calc_volume(signed=True)>0 and all(f.calc_area()>1e-6 for f in bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    assert 20<=len(mesh.polygons)<=50 and all(len(p.vertices)==3 for p in mesh.polygons)
    obj=bpy.data.objects.new(mesh.name,mesh)
    scene.collection.objects.link(obj)
    print('Amber',kind,'triangles',len(mesh.polygons),'centred',tuple(round(c,6) for c in sum((Vector(v) for v in obj.bound_box),Vector())/8))
    return obj

chosen=stone(selected)
if __name__=="__main__":
    with (root/'Art/RawAmber.txt').open('w',encoding='ascii',newline='\n') as f:
        f.write('mesh fxRawAmber\n')
        for face in chosen.data.polygons:
            coords=[n for v in face.vertices for n in chosen.data.vertices[v].co]
            rgb=bytes.fromhex(palette[face.material_index])
            f.write(' '.join(f'{n:.6f}' for n in coords)+' %d %d %d 0\n'%tuple(rgb))
    chosen.name='fxRawAmber'
    chosen.select_set(True)
    bpy.context.view_layer.objects.active=chosen
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Art/RawAmber.blend'),compress=True)
