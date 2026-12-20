"""Localiser les contacts après superposition, inertie et appuis dans Unreal.

Lecture des rangées transmises au matériau par le banc -SkinTrace.
Les intersections de surfaces guident l'inspection. Un objet tenu, une
courroie ou une facette recouverte ne prouvent pas un défaut à l'écran.
"""
from collections import Counter, defaultdict
import argparse
import csv
import json
from pathlib import Path
import struct
import sys

import numpy as np
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from HeroAudit import facet
from HeroExport import ROOT, open_source, sha256
from BowAudit import parts


def ranger_labels():
    # Bow, string and arrow have different attachment rules. The bow
    # itself is grouped with the glove in the weight table.
    source, sig, _, objects, _ = open_source(2)
    labels = []
    for obj, regions in parts([ob for group in objects for ob in group]).items():
        lookup = {face:key for key, group in regions.items() for face in group}
        obj.data.calc_loop_triangles()
        for tri in obj.data.loop_triangles:
            face = tuple(obj.data.polygons[tri.polygon_index].vertices)
            labels.append(lookup[face])
    assert sha256(source)==sig
    return np.array(labels)


def joint_contract(hero,names,manifest):
    """Where the source has no local travel, a blend must not detach a joint."""
    path=f'Content/Motions/hero{hero}.pose'
    assert sha256(ROOT/path)==manifest['outputs'][path]
    data=(ROOT/path).read_bytes()
    magic,count,clips,_,_=struct.unpack_from('<4sIIIf',data)
    assert magic==b'SKA1' and count==len(names)
    layout=np.dtype([('name','S48'),('parent','<i4'),('pivot','<f4',3),('end','<f4',3)])
    rig=np.frombuffer(data,dtype=layout,count=count,offset=20)
    assert [key.decode() for key in rig['name']]==names
    assert all(-1<=p<j for j,p in enumerate(rig['parent']))
    offset=20+layout.itemsize*count
    travel=np.zeros(count)
    for _ in range(clips):
        tag,n,time=struct.unpack_from('<24sIf',data,offset)
        offset+=32
        keys=np.frombuffer(data,'<f4',count=n*count*10,offset=offset).reshape(n,count,10)
        offset+=n*count*40
        # Rotate the pivot itself by the exported quaternion. Read actual
        # authored displacement including non-uniform scale and translation.
        base=rig['pivot'][None,:,:]
        xyz=base*keys[:,:,7:]
        q=keys[:,:,3:6]
        swing=2*np.cross(q,np.cross(q,xyz)+keys[:,:,6:7]*xyz)
        move=keys[:,:,:3]+(xyz-base)+swing
        travel=np.maximum(travel,np.linalg.norm(move,axis=2).max(axis=0))
    assert np.isfinite(travel).all() and offset==len(data)
    rigid=(travel<.0001)&(rig['parent']>=0)
    # A missing/translated shoulder must not silently demote a critical
    # chain to an untested joint. Other keys legitimately slide or float.
    free={'root','pelvis'}
    if hero==2:
        free.update(('weapon.L','weapon.R'))
    if hero==6:
        free.update(('focus.L','thigh.L','thigh.R'))
    assert set(np.asarray(names)[~rigid])==free,(hero,np.asarray(names)[~rigid])
    ids=np.flatnonzero(rigid)
    pivots=np.column_stack([rig['pivot'][ids],np.ones(len(ids))])
    return ids,rig['parent'][ids],pivots,np.asarray(names)[ids]


def separation(matrices,contract):
    ids,parents,centres,names=contract
    before=np.einsum('ijk,ik->ij',matrices[parents],centres)
    after=np.einsum('ijk,ik->ij',matrices[ids],centres)
    return np.linalg.norm(after-before,axis=1)*1000


def mesh(hero):
    manifest = json.loads((ROOT/f'Art/Heroes/hero{hero}.json').read_text(encoding='utf8'))
    names = manifest['bones']
    path = f'Art/Rigs/hero{hero}.tri'
    assert sha256(ROOT/path)==manifest['outputs'][path]
    raw = (ROOT/path).read_bytes()
    faces = np.frombuffer(raw,dtype=facet,offset=12)['corner']
    assert raw[:12]==struct.pack('<4sII',b'SKM1',len(names),len(faces))
    # Dominant group for reporting only. Deform with all actual weights.
    weight = np.zeros((len(faces),len(names)),dtype=np.float32)
    np.add.at(weight,(np.arange(len(faces))[:,None,None],faces['joints']),faces['weights'])
    groups = np.array(names, dtype='U36')[weight.argmax(axis=1)]
    part = np.fromfile(ROOT/f'Art/Rigs/hero{hero}.parts',dtype='u1')
    if hero==7:
        # The secondary grip on the common shaft follows the dominant
        # wrist. Keep its identity on the left for counting both grips.
        groups[(part==4)&(groups=='hand.R')]='hand.L'
    if hero==6:
        groups[np.isin(groups,['focus.L','crystal.L'])]='weapon.L'
    if hero==2:
        labels=ranger_labels()
        assert len(labels)==len(faces)
        for name in ('arrow','bow','string'):
            groups[labels==name]=name
        # The quiver, including the three spare arrows, is weighted to
        # the chest. Isolate only the cylinder built in Ranger.py. Do
        # not excuse a chest collision during extraction or at rest.
        start=np.array([-.435,-.11,.79])
        axis=np.array([-.33,.355,1.538])-start
        length=np.linalg.norm(axis)
        axis/=length
        delta=faces['p']-start
        t=delta@axis
        radial=np.linalg.norm(delta-t[:,:,None]*axis,axis=2)
        inside=(radial<.151)&(t>=-.001)&(t<=length+.5)
        tube=(groups=='chest')&inside.all(1)
        assert int(tube.sum())==486, 'Recheck the quiver against Ranger.blend'
        groups[tube]='quiver'
    for category in ('index','middle','ring','thumb','little'):
        for side in ('.L','.R'):
            groups[np.char.startswith(groups,category+'.')&np.char.endswith(groups,side)]='hand'+side
    held = sorted(set(groups)&{'weapon.L','weapon.R','bow','arrow','string'})
    assert held and len(held)==(3 if hero==2 else 1 if hero==7 else 2), (hero,held)
    # Compact only identical transforms. Material and UV seams do not
    # affect geometric clearance.
    values = faces.reshape(-1)
    packed = np.column_stack([values['p'],values['joints'],values['weights']])
    unique, indices = np.unique(packed,axis=0,return_inverse=True)
    xyz = np.column_stack([unique[:,:3],np.ones(len(unique),dtype=np.float32)])
    indices = indices.reshape(-1,3)
    channels = []
    for j in range(4):
        mask = unique[:,7+j]>0
        channels.append((mask,unique[mask,3+j].astype(int),xyz[mask]*unique[mask,7+j,None]))
    # Precompute rest vertices and face indices per group. Only build a
    # tree when the two bounds overlap in the deformed pose.
    chunks = {}
    for key in sorted(set(groups)):
        ids, local=np.unique(indices[groups==key],return_inverse=True)
        chunks[str(key)] = (ids,local.reshape(-1,3).tolist())
    assert all('hand.'+hand in chunks for hand in ('R','L'))
    return len(names), len(xyz), channels, chunks, [str(k) for k in held], joint_contract(hero,names,manifest)


def poses(root, hero, bones):
    src=root/f'H{hero}-Current'
    trace=defaultdict(list)
    with src.with_suffix('.csv').open(encoding='utf-8-sig') as f:
        for entry in csv.DictReader(f):
            if entry['kind']=='pose' and int(entry['id'])//100==hero:
                assert int(entry['actor'])==1<<32
                trace[int(entry['frame'])].append((int(entry['id'])%100, float(entry['value'])))
    raw = np.fromfile(src.with_suffix('.skin'),dtype='<f4').reshape(-1,4+bones*3,4)
    assert np.isfinite(raw).all()
    expected = np.arange(360)+24+361*hero
    assert len(trace)==len(raw)==360 and np.array_equal(raw[:,0,1],expected), (hero,len(trace),len(raw))
    assert set(trace)==set(expected)
    assert (raw[:,0,0]==2101).all() and (raw[:,0,2]==hero).all() and (raw[:,0,3]==bones).all()
    axes=raw[:,1:4,:3]
    scale=np.linalg.norm(axes[:,0],axis=1)
    assert np.all(scale>0) and np.all(scale<500)
    basis=axes/scale[:,None,None]
    assert np.max(abs(basis @ basis.transpose(0,2,1)-np.eye(3)))<1.e-5
    rows=raw[:,4:,:].reshape(-1,bones,3,4)+raw[:,None,1:4,:]
    # Work in the unrotated, unscaled instance. Contact is invariant to
    # its orientation and uniform world scale.
    rows=basis[:,None].transpose(0,1,3,2) @ rows/scale[:,None,None,None]
    for i,(frame,matrices) in enumerate(zip(expected,rows)):
        names=' '.join(f'{clip}@{at:.2f}' for clip,at in trace[frame])
        yield i,frame,names,matrices,dict(trace[frame])


def clashes(chunks,held,positions):
    limits = {}
    trees = {}
    def tree(key):
        if key not in trees:
            ids,faces=chunks[key]
            trees[key]=BVHTree.FromPolygons(positions[ids].tolist(),faces,all_triangles=True)
        return trees[key]
    for key,(ids,_) in chunks.items():
        block=positions[ids]
        limits[key]=block.min(axis=0),block.max(axis=0)
    for item in held:
        lo,hi=limits[item]
        if max(hi-lo)<.0001:
            assert item=='arrow'
            continue
        for name,(low,high) in limits.items():
            if name==item or (name in held and name<item):
                continue
            if any(hi<low) or any(high<lo) or max(high-low)<.0001:
                continue
            touches=tree(item).overlap(tree(name))
            if touches:
                yield item,name,len(touches)


def quiver():
    """Read two endpoints in the chest frame from the full idle take."""
    manifest=json.loads((ROOT/'Art/Heroes/hero2.json').read_text(encoding='utf8'))
    names=manifest['bones']
    data=(ROOT/'Content/Motions/hero2.pose').read_bytes()
    head=20+76*len(names)
    tag,count,_=struct.unpack_from('<24sIf',data,head)
    assert tag.rstrip(b'\0')==b'idle'
    keys=np.frombuffer(data,'<f4',offset=head+32,count=10*count*len(names)).reshape(count,-1,10)
    chest=names.index('chest')
    bolt=names.index('weapon.R')
    rest=np.asarray(manifest['archery'][:2])
    points=np.tile(rest,(count,1,1))
    j=bolt
    while j!=chest:
        row=keys[:,j,None,:]
        q=row[:,:,3:6]
        xyz=points*row[:,:,7:]
        points=xyz+row[:,:,:3]+2*np.cross(q,np.cross(q,xyz)+row[:,:,6:7]*xyz)
        j=struct.unpack_from('<i',data,20+76*j+48)[0]
        assert j>=0
    assert np.max(abs(points-points[0]))<.00001
    return chest,bolt,np.column_stack([rest,np.ones(2)]),np.column_stack([points[0],np.ones(2)])


def haft():
    """Recover the left grip in the moving right-hand frame from every key."""
    manifest=json.loads((ROOT/'Art/Heroes/hero7.json').read_text(encoding='utf8'))
    names=manifest['bones']
    raw=(ROOT/'Content/Motions/hero7.pose').read_bytes()
    n=len(names)
    j=20+n*76
    blocks=[]
    for _ in range(struct.unpack_from('<I',raw,8)[0]):
        tag,count,_=struct.unpack_from('<24sIf',raw,j)
        j+=32
        blocks.append(np.frombuffer(raw,'<f4',offset=j,count=10*count*n).reshape(count,n,10))
        j+=40*count*n
    assert j==len(raw)
    poses=np.concatenate(blocks,axis=0).astype(float)
    left,right=map(names.index,('hand.L','hand.R'))
    start=np.asarray(struct.unpack_from('<fff',raw,20+left*76+52))
    # Include directions around the wrist. Checking the centre alone
    # would miss a twisted cuff.
    anchors=start+np.vstack((np.zeros(3),np.eye(3)*.1))
    def chain(bone,points):
        pts=np.tile(points,(len(poses),1,1))
        while bone>=0:
            row=poses[:,bone,None,:]
            q=row[:,:,3:6]
            xyz=pts*row[:,:,7:]
            pts=xyz+row[:,:,:3]+2*np.cross(q,np.cross(q,xyz)+row[:,:,6:7]*xyz)
            bone=struct.unpack_from('<i',raw,20+76*bone+48)[0]
        return pts
    target=chain(left,anchors)
    basis=chain(right,np.vstack((np.zeros(3),np.eye(3))))
    inverse=np.linalg.inv(basis[:,1:,:]-basis[:,:1,:])
    relative=(target-basis[:,:1,:]) @ inverse
    assert np.max(abs(relative-relative[0]))<.00001
    return left,right,np.column_stack([anchors,np.ones(4)]),np.column_stack([relative[0],np.ones(4)])


def shaft_gap(binding,matrices):
    left,right,hand,grip=binding
    drift=matrices[left]@hand.T-matrices[right]@grip.T
    return float(np.linalg.norm(drift,axis=0).max()*1000)


def grip_contacts(hero):
    # The Mage's orb and the Oracle's ice crystal float. The trident lies
    # within the Oracle's curled fingers without intersecting a face. Its
    # wrist and shaft are covered by the rigid joint test instead.
    if hero==6:
        return set()
    if hero==2:
        return {('bow','hand.L')}
    if hero==7:
        return {('weapon.R','hand.L'),('weapon.R','hand.R')}
    return {('weapon.'+side,'hand.'+side) for side in ('R' if hero==3 else 'RL')}


def archery(take,socket,matrices):
    allowed={('bow','string'),('string','hand.R'),('arrow','hand.R'),('arrow','string')}
    chest,bolt,rest,packed=socket
    # The attack alone is sampled at twice the authored rate. The first
    # two authored frames carry the arrow in the quiver through the turn.
    sample=1+(take.get(3,1)-1)*.5
    distance=None
    if sample<=4.5:
        allowed.update(('arrow',k) for k in ('cape0','cape1','cape2'))
    if sample<5:
        # The tip of the extracted arrow clears the other fletchings
        # between keys 4.5 and 5. The forearm remains checked throughout.
        allowed.add(('arrow','quiver'))
    if sample<3 or 9 in take or 10 in take:
        drift=matrices[bolt]@rest.T-matrices[chest]@packed.T
        distance=float(np.linalg.norm(drift,axis=0).max()*1000)
    return allowed,distance


def contacts(count,channels,chunks,held,matrices):
    coords=np.zeros((count,3),dtype=np.float32)
    for mask,joints,vertices in channels:
        if len(joints):
            coords[mask]+=np.einsum('ijk,ik->ij',matrices[joints],vertices)
    assert np.isfinite(coords).all() and np.max(np.abs(coords))<15
    return clashes(chunks,held,coords)


def audit(root,hero,body,writer):
    bones,count,channels,chunks,held,contract=body
    offsets=[]
    packed=[]
    socket=quiver() if hero==2 else None
    binding=haft() if hero==7 else None
    grips=grip_contacts(hero)
    unexpected=Counter()
    groups=defaultdict(list)
    keys=Counter()
    for i,frame,layers,matrices,take in poses(root,hero,bones):
        allowed=set(grips)
        if socket:
            extra,gap=archery(take,socket,matrices)
            allowed.update(extra)
            if gap is not None:
                packed.append(gap)
        if binding:
            packed.append(shaft_gap(binding,matrices))
        touched=set()
        offsets.append(separation(matrices,contract))
        for item,part,total in contacts(count,channels,chunks,held,matrices):
            touched.add((item,part))
            keys[item,part]+=1
            groups[item,part].append((total,i,layers))
            writer.writerow([root.name,hero,i,frame,layers,item,part,total])
        for pair in touched-allowed:
            unexpected['cross',*pair]+=1
        for pair in grips-touched:
            unexpected['missing',*pair]+=1
    gaps=np.asarray(offsets)
    at,bone=np.unravel_index(np.argmax(gaps),gaps.shape)
    failures=int((gaps>.1).sum())
    print(f'JOINT {hero} {root.name} rigid={gaps.shape[1]} steps={gaps.size} '
          f'max_mm={gaps[at,bone]:.6f} {contract[3][bone]} at={at} over={failures}',flush=True)
    print(f'DRAW {hero} {root.name} 360 frames {count} points',flush=True)
    for (item,other),n in sorted(keys.items()):
        hits,at,layers=max(groups[item,other])
        print(f'TOUCH {hero} {item} {other} frames={n} peak={hits} at={at} {layers}',flush=True)
    if socket or binding:
        measure='QUIVER' if socket else 'HAFT'
        assert packed
        outside=sum(gap>.1 for gap in packed)
        print(f'{measure} {root.name} cases={len(packed)} outside={outside} max_mm={max(packed):.6f}')
        failures+=outside
    for key,n in sorted(unexpected.items()):
        print(f'REVIEW {hero} {key} frames={n}',flush=True)
        failures+=n
    return failures


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('output',type=Path)
    p.add_argument('batches',nargs='+',type=Path)
    p.add_argument('--heroes',nargs='+',type=int,choices=range(9),default=list(range(9)))
    p.add_argument('--check',action='store_true',help='refuser les ruptures de chaîne et les contacts inattendus')
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    if not args.output.resolve().is_relative_to((ROOT/'Local').resolve()):
        raise ValueError('Sortie de recherche réservée à Local')
    faults=0
    with args.output.open('x',encoding='utf-8',newline='') as out:
        writer=csv.writer(out,delimiter='\t',lineterminator='\n')
        writer.writerow(['Prise','Héros','Image locale','Image','Couches','Accessoire','Région','Paires de facettes'])
        for hero in args.heroes:
            geo=mesh(hero)
            for batch in args.batches:
                faults+=audit(batch,hero,geo,writer)
    if args.check and faults:
        raise ValueError(f"{faults} écarts à contrôler")
    print('PASS',len(args.batches)*len(args.heroes)*360,'material frames decoded')
