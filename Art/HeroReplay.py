"""Contrôler les positions et contacts des armes pendant un acte entier.

Après QA/OmegaReplay.ps1 -SkinTrace. Ouvrir dans Blender sans scène.
Indices de partie 0 à 53, six par classe. Les sorties restent dans Local.
"""
import argparse
from collections import Counter
import csv
from pathlib import Path
import sys
import numpy as np

sys.dont_write_bytecode = True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from HeroClearance import (ROOT, archery, contacts, grip_contacts, haft, mesh,
                           quiver, separation, shaft_gap)

sys.path.insert(0,str(ROOT/'QA'))
from HeroPlayback import receipt


def stream(folder, index, bones):
    hero = index//6
    raw,stride,steps,keys,weights,hidden,ending=receipt(folder,index,bones,displays=True)
    n=len(steps)
    print('INPUT',index,'H',hero,'poses',n,'hors champ',hidden,'fin',ending,flush=True)
    if stride==13:
        print('DISPLAYS',index,'poses sans pas supplémentaire',int(raw[:,12,2].sum()),flush=True)
    for start in range(0,n,256):
        part = raw[start:start+256]
        base = part[:,1:4,:3]
        scale = np.linalg.norm(base[:,0],axis=1)
        assert np.all((scale>0)&(scale<500))
        axes = base/scale[:,None,None]
        assert np.max(abs(axes @ axes.transpose(0,2,1)-np.eye(3)))<1.e-5
        rows = part[:,stride:].reshape(-1,bones,3,4)+part[:,None,1:4,:]
        shape = axes[:,None].transpose(0,1,3,2) @ rows/scale[:,None,None,None]
        for i,matrices in enumerate(shape,start):
            # Two pictures may have identical step numbers. Keep the
            # frame number used by CAPTURE and whether it was held.
            display=tuple(map(int,raw[i,12,:3])) if stride==13 else ('','','')
            yield steps[i], matrices, keys[i], weights[i], raw[i,4], display


def inspect(folder,index,body,sink):
    hero = index//6
    bones,count,channels,chunks,held,contract = body
    socket=quiver() if hero==2 else None
    binding=haft() if hero==7 else None
    grips=grip_contacts(hero)
    reasons=Counter()
    peak=gap=0
    n=failures=0
    for step,matrices,keys,weights,state,display in stream(folder,index,bones):
        n+=1
        offsets=separation(matrices,contract)
        peak=max(peak,float(offsets.max()))
        bad=[('pivot',contract[3][j],float(offsets[j])) for j in np.flatnonzero(offsets>.1)]
        permitted=set(grips)
        if socket:
            # The input receipt records authored frame numbers, whereas
            # archery() reads the doubled sample number from -Motion.
            take={i:float(v) for i,v in enumerate(keys) if v}
            if 3 in take:
                take[3]=1+2*(take[3]-1)
            other,drift=archery(take,socket,matrices)
            permitted.update(other)
            if drift is not None:
                gap=max(gap,drift)
                if drift>.1:
                    bad.append(('flèche','carquois',drift))
        if binding:
            drift=shaft_gap(binding,matrices)
            gap=max(gap,drift)
            if drift>.1:
                bad.append(('manche','gauche',drift))
        touched={(a,b):total for a,b,total in contacts(count,channels,chunks,held,matrices)}
        bad.extend((a,b,touched[a,b]) for a,b in sorted(touched.keys()-permitted))
        bad.extend((a,b,'absent') for a,b in sorted(grips-touched.keys()))
        if bad:
            layers=' '.join(f'{j}@{x:.3f}/{weights[j]:.3f}' for j,x in enumerate(keys) if x)
            failures+=1
            for weapon,part,value in bad:
                reasons[weapon,part]+=1
                sink.writerow([index,hero,step,weapon,part,value,layers,*state,*display])
    print(f'REPLAY {index} H{hero} poses={n} joints={n*len(contract[0])} '
          f'peak_mm={peak:.6f} socket_mm={gap:.6f} review={failures}',dict(reasons),flush=True)
    return n,failures


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    p.add_argument('output',type=Path)
    p.add_argument('--indices',type=int,nargs='+',choices=range(54),default=list(range(54)))
    p.add_argument('--check',action='store_true')
    args=p.parse_args(sys.argv[sys.argv.index('--')+1:])
    assert len(set(args.indices))==len(args.indices)
    for path in (args.folder,args.output):
        if not (ROOT/'Local').resolve() in path.resolve().parents:
            raise ValueError('Entrées et sorties réservées à Local')
    total=failed=0
    model=None
    with args.output.open('x',encoding='utf8',newline='') as out:
        writer=csv.writer(out,delimiter='\t',lineterminator='\n')
        writer.writerow('Partie Héros Pas Élément Région Mesure Poses Préparation Retour Esquive Marche Image Rendu Suspension'.split())
        for index in sorted(args.indices):
            if model!=index//6:
                model=index//6
                geo=mesh(model)
            n,issues=inspect(args.folder,index,geo,writer)
            total+=n
            failed+=issues
            out.flush()
    print('TOTAL',total,'poses, à revoir',failed,flush=True)
    if args.check and failed:
        raise ValueError('Contacts à examiner')
