"""Relire le tableau final en jeu, indépendamment des compteurs d'animation.

L'index de la classe vient des commandes du parcours et du contrôle des
places dans ActTour. Ce rapprochement détecte une permutation, une chute
vers un modèle commun ou un décor au premier plan. Une obstruction
commune à tous les témoins exige encore une lecture des prises originales.
"""
import argparse
from pathlib import Path
import math
import re

import numpy as np
from PIL import Image


def crop(path, side=0.):
    # Same focal point at 1.8 s. Sample the face, chest and legs without
    # the localized title. Off-centre players are at slightly different depths.
    with Image.open(path) as image:
        w,h = image.size
        assert w >= 1280 and h >= 720
        a = math.radians(12)
        b = math.radians(18)
        ahead = -1.3 + .37*side**2 + .87*math.cos(a)
        sideways = 1.99*side + .87*math.sin(a)
        depth = 32 + math.cos(b)*ahead
        step = min(h, w/1.62)/720 * 32/depth
        x = w/2 + sideways*90*step
        y = h/2 - math.sin(b)*ahead*90*step
        rect = tuple(round(c) for c in (x-51*step,y-75*step,x+51*step,y+110*step))
        region = image.crop(rect).convert('RGB').resize((34,62),Image.Resampling.BOX)
        return np.asarray(region,dtype=np.float32)


def compare(tag,hero,seen,templates):
    error = np.abs(templates-seen).mean(axis=(1,2,3))
    nearest,second = error.argsort()[:2]
    best,gap = error[nearest],error[second]-error[nearest]
    if hero!=nearest or best>15 or gap<5:
        raise ValueError(f'{tag} · attendu H{hero}, plus proche H{nearest}, '
                         f'erreur {best:.2f}, avance {gap:.2f}')
    return float(best),float(gap)


def campaigns(root):
    frames = []
    for k in range(54):
        case = root/f'{k:02d}'
        folder = case/'Saved/BancEssai/InputProof'
        hero=k//6
        if (case/'Input.tsv').read_text(encoding='ascii').split()[1]!=str(hero):
            raise ValueError(case)
        log = (folder/'run.log').read_text(encoding='utf-8-sig')
        if not re.search(fr'^TABLEAU hero={hero} scale=1\.270\s*$',log,re.M):
            raise ValueError(case)
        frames.append(crop(folder/'victory.png'))
    shots=np.stack(frames).reshape(9,6,*frames[0].shape)
    # Leave the tested orientation out of every candidate, including its own.
    for plan in range(6):
        reference=np.median(np.delete(shots,plan,axis=1),axis=1)
        for h in range(9):
            yield compare(f'{root}/{6*h+plan:02d}',h,shots[h,plan],reference)


def roster(group):
    return (0,3) if group==9 else (0,2,3) if group==10 else range(4)


def parties(root,other):
    if root.samefile(other):
        raise ValueError('Deux captures indépendantes requises')
    def get(folder,group,side):
        return crop(folder/f'victory-party-{group:02d}.png',side)
    for group in range(11):
        seats=roster(group)
        for order,seat in enumerate(seats):
            hero=(group+2*seat)%9
            side=order-(len(seats)-1)/2
            if group<10:
                # Both survivors in a duo occupy exactly the two central
                # positions of a full party. Their seat numbers need not.
                column=int(side+1.5)
                samples=[get(other,(k-2*column)%9,side) for k in range(9)]
                yield compare(f'{root} groupe {group}, place {seat}',hero,get(root,group,side),np.stack(samples))
            else:
                # A trio has unique positions. Compare only across languages.
                error = np.abs(get(root,group,side)-get(other,group,side)).mean()
                if error>15:
                    raise ValueError(f'{root} trio, place {seat} · erreur {error:.2f}')
                yield float(error),None


def summary(name, samples):
    rows=list(samples)
    gaps=[g for _,g in rows if g is not None]
    print(f'{name} · {len(rows)} vues, écart RVB max {max(row[0] for row in rows):.2f}/255, '
          f'{len(gaps)} comparaisons aux neuf classes, avance min {min(gaps):.2f}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--replays',type=Path)
    p.add_argument('--party',type=Path,nargs=2)
    args=p.parse_args()
    if args.replays:
        summary('Victoire solo', campaigns(args.replays))
    if args.party:
        summary('Tableau de groupe', parties(*args.party))
    if not (args.replays or args.party):
        p.error('Indiquer --replays ou --party')
