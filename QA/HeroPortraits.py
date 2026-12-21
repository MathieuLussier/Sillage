"""Contrôle des images effectivement affichées dans les captures Unreal.

Le modèle 3D est contrôlé par ActTrial et Motion. Ici, la couleur est lue
seulement dans l'intérieur opaque de chaque silhouette. Chaque candidat est
comparé aux neuf PNG, aux UV et au pas du pixel du canevas. Aucune capture
de référence n'est remplacée. Dépendances de QA locales, Pillow et NumPy.
"""
import argparse
from pathlib import Path
from functools import lru_cache
import numpy as np
from PIL import Image

ART=Path(__file__).resolve().parents[1]/'Content'/'Atelier'
WHOLE=(0,0,1,1)
CENTER=(.01,.04,-.015,.025,.035,.035,.02,.05,.04)
FACE=(.19,.15,.62,.62)
STRIP=(.22,.16,.56,.60)
IMAGES=np.stack([np.asarray(Image.open(ART/('Reaper.png' if h==7 else f'hero{h}.png')).convert('RGBA')) for h in range(9)])

@lru_cache(maxsize=8)
def read(file):
    return np.array(Image.open(file).convert('RGB'))

@lru_cache(maxsize=96)
def models(uv,width,height):
    a,b,du,dv=uv
    # Exclure le cadre et le haut des noms. L'échantillonnage en U/V
    # traite aussi les écrans 21:9 sans redimensionner le fichier témoin.
    cols=np.linspace(.071,.929,33)
    rows=np.linspace(.071,.929,33)
    xf,yf=np.meshgrid(cols,rows)
    tx=((a+du*xf)*IMAGES.shape[2]).astype(int)
    ty=((b+dv*yf)*IMAGES.shape[1]).astype(int)
    refs=IMAGES[:,ty,tx].astype(np.float32)
    return xf*width,yf*height,refs[:,:,:,:3],refs[:,:,:,3]>.99*255

def compare(file,hero,x,y,w,h,uv=WHOLE,move=False):
    pixels=read(file)
    height,width=pixels.shape[:2]
    scale=min(width/1600,height/900)
    if uv==WHOLE and w>=180:
        x+=w*CENTER[hero]
    left=width/2+(x-800)*scale
    top=height/2+(y-450)*scale
    xs,ys,colors,mask=models(uv,w*scale,h*scale)
    best=np.full(9,np.inf)
    for dx in (np.linspace(-3.3*scale,3.3*scale,9) if move else (0.,)):
        measured=pixels[(top+ys).astype(int),(left+xs+dx).astype(int)]
        error=np.abs(colors-measured).mean(axis=-1)
        mae=(mask*error).sum(axis=(1,2))/mask.sum(axis=(1,2))
        best=np.minimum(best,mae)
    first,second=np.argsort(best)[:2]
    if first!=hero or best[hero]>26 or best[second]-best[first]<7:
        raise ValueError(f'{file} H{hero} trouvé H{first}, écarts {best.round(2)}')
    return best[hero],best[second]-best[first]

def portraits(root):
    for hero in range(9):
        yield 'Solo',compare(root/f'picker-{hero}.png',hero,519,73,562,562,move=True)
        for k in range(9):
            yield 'Armurerie',compare(root/f'armory-body-{hero}.png',k,408+89*k,17,71,76,STRIP)
        for h,x in ((2,1097),(hero,1227),(6,1357)):
            yield 'Options coop',compare(root/f'coop-options-{hero}.png',h,x,336,104,104,FACE)
        yield 'Choix du salon',compare(root/'room-portraits.png',hero,286+116*hero,370,102,102,FACE)
        for j in range(4):
            yield 'Aperçu du salon',compare(root/f'room-preview-{hero}.png',(hero+j+7)%9,93+369*j,240,307,307)

def compact(file, hero, left, top, side, corner=False, badge=False):
    """Pour les petites cases, prendre le centre réel de chaque pixel écran.

    Le HUD reste attaché au bord de l'écran en 21:9. Le badge des points
    disponibles et le bord du cadre ne font pas partie du portrait.
    """
    image=read(file)
    height,width=image.shape[:2]
    scale=min(width/1600,height/900)
    x=left*scale+(0 if corner else width/2-800*scale)
    y=top*scale+(0 if corner else height/2-450*scale)
    length=side*scale
    iy,ix=np.mgrid[int(y):int(y+length),int(x):int(x+length)]
    u,v=(ix+.5-x)/length,(iy+.5-y)/length
    keep=(u>.09)&(u<.91)&(v>.09)&(v<.91)
    if badge:
        keep&=~((u>.53)&(v<.32))
    a,b,du,dv=FACE
    tx=((a+du*u[keep])*IMAGES.shape[2]).astype(int)
    ty=((b+dv*v[keep])*IMAGES.shape[1]).astype(int)
    ref=IMAGES[:,ty,tx].astype(np.float32)
    opaque=ref[:,:,3]>.99*255
    assert opaque.sum(axis=1).min()>=80
    distance=np.abs(ref[:,:,:3]-image[iy[keep],ix[keep]]).mean(axis=-1)
    errors=(opaque*distance).sum(axis=1)/opaque.sum(axis=1)
    first,second=np.argsort(errors)[:2]
    if first!=hero or errors[hero]>26 or errors[second]-errors[first]<7:
        raise ValueError(f'{file} H{hero} trouvé H{first}, écarts {errors.round(2)}')
    return errors[hero],errors[second]-errors[first]


def identity(root):
    for hero in range(9):
        for k in range(9):
            yield 'Talents',compact(root/f'tree-{hero}.png',k,867+72*k,120,58,badge=True)
        yield 'Guide',compact(root/f'guide-class-{hero}.png',hero,987,120,64)
        yield 'Techniques',compact(root/f'technique-{hero}.png',hero,985,277,130)
        yield 'En combat',compact(root/f'hud-face-{hero}.png',hero,35,34,62,corner=True)
        yield 'Bilan',compact(root/f'score-face-{hero}.png',hero,110,330,42)


def effects(root):
    for seat in range(2):
        for shot in ('frost','ossuary'):
            file=root/f'Peer{seat+1}'/f'{shot}.png'
            yield 'Combat coop',compact(file,(8,6)[seat],35,34,62,corner=True)
            yield 'Allié',compact(file,(6,8)[seat],66,195,36,corner=True)

def launch(root):
    for seat in range(2):
        path=root/f'Peer{seat+1}'
        yield 'Combat après salon',compact(path/'lobby-combat.png',seat,35,34,62,corner=True)
        yield 'Allié après salon',compact(path/'lobby-combat.png',1-seat,66,195,36,corner=True)
        yield 'Aube en salon',compact(path/'lobby-study.png',seat,867+72*seat,120,58,badge=True)


def duo(root):
    for seat in range(2):
        for hero in range(9):
            img=root/f'Peer{seat+1}'/f'lobby-hero-{hero}.png'
            for j in range(2):
                yield 'Hôte' if not seat else 'Invité',compare(img,(hero+j-seat)%9,93+369*j,240,307,307,move=True)

def sample_grid(file,x,y,w,h,uv=WHOLE,n=72):
    pixels=read(file)
    height,width=pixels.shape[:2]
    scale=min(width/1600,height/900)
    left=width/2+(x-800)*scale
    top=height/2+(y-450)*scale
    a,b,du,dv=uv
    r=np.linspace(.04,.96,n)
    sx=(left+r*w*scale).astype(int)
    sy=(top+r*h*scale).astype(int)
    observed=pixels[sy[:,None],sx].astype(np.float32)
    return observed,b+dv*(sy+.5-top)/(h*scale),a+du*(sx+.5-left)/(w*scale)


def similarity(seen,reference,valid):
    # The two neighbours use half opacity. Compare horizontal and vertical
    # RGB differences inside the artwork, independent of overall contrast.
    total=np.zeros(3)
    for k in (0,1):
        mask=np.moveaxis(valid,k,0)
        inside=mask[:-1]&mask[1:]
        x=np.diff(np.moveaxis(seen,k,0),axis=0)[inside]
        y=np.diff(np.moveaxis(reference,k,0),axis=0)[inside]
        total+=[(x*x).sum(),(y*y).sum(),(x*y).sum()]
    return total[2]/max(1.,np.sqrt(total[0]*total[1]))


def neighbours(root):
    for hero in range(9):
        file=root/f'picker-{hero}.png'
        for side in (-1,1):
            seen,v,u=sample_grid(file,610+side*522+380*CENTER[(hero+side)%9],164,380,380)
            cols=(u*IMAGES.shape[2]).astype(int)
            rows=(v*IMAGES.shape[1]).astype(int)
            refs=IMAGES[:,rows[:,None],cols,:].astype(np.float32)
            scores=np.array([similarity(seen,r[:,:,:3],r[:,:,3]>.99*255) for r in refs])
            first,second=np.argsort(-scores)[:2]
            expected=(hero+side)%9
            lead=scores[first]-scores[second]
            if first!=expected or scores[first]<.8 or lead<.4:
                raise ValueError(f'{file} côté {side}, H{expected} attendu, scores {scores.round(3)}')
            yield scores[first],lead


def banner(file,display=False):
    if display:
        seen,v,u=sample_grid(file,1044,298,470,191,(.12,0,.81,1),137)
    else:
        seen,v,u=sample_grid(file,0,0,1600,783,(.212,0,.663,1),223)
    ref=read(ART/'Banniere.png')
    colors=ref[(v*ref.shape[0]).astype(int)[:,None],(u*ref.shape[1]).astype(int)].astype(np.float32)
    # Limit the test to the plume, back, helmet and shoulder. Otherwise
    # the unchanged sky and mountains can hide an obsolete hero.
    area=(u>.68)&(u<.757)&(v[:,None]>.33)&(v[:,None]<.655)
    score=similarity(seen,colors,area)
    if score<.8:
        raise ValueError(f'{file} chevalier de la bannière différent, score {score:.3f}')
    return score

def playthroughs(root):
    # The source of the expected class is the control stream prepared before
    # the Windows run. Use the first weapon attack, both events when distinct
    # and, once the victory shot has resolved, the score table.
    for index in range(54):
        run=root/f'{index:02d}'
        tag,model,seed,automatic,first,second=(run/'Input.tsv').read_text(encoding='ascii').splitlines()[0].split()
        hero=index//6
        if tag!='S' or int(model)!=hero or int(automatic)!=int(index%6==5) or int(seed)<=0:
            raise ValueError(f'{run} classe ou commandes de l’essai incorrectes')
        path=run/'Saved'/'BancEssai'/'InputProof'
        events=['opening','point-a']+(['point-b'] if first!=second else [])
        for event in events:
            yield 'Acte · '+event,compact(path/f'{event}.png',hero,35,34,62,corner=True)
        # The first pilot build only caught the appearance of the hero in
        # the final scene. Its results.png is not the later score table.
        if 'TABLEAU ' in (path/'run.log').read_text(encoding='utf-8-sig'):
            yield 'Acte · résultats',compact(path/'results.png',hero,110,330,42)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('tour',type=Path)
    p.add_argument('--lobby',type=Path)
    p.add_argument('--effects',type=Path)
    p.add_argument('--replays',type=Path,help='54 répertoires de contrôle InputProof')
    p.add_argument('--identity',action='store_true')
    p.add_argument('--menus',nargs='+',type=Path,help='MenuTour directories')
    args=p.parse_args()
    stats={}
    for group,res in portraits(args.tour):
        stats.setdefault(group,[]).append(res)
    if args.identity:
        for group,res in identity(args.tour):
            stats.setdefault(group,[]).append(res)
        sides=list(neighbours(args.tour))
        print(f'Voisins · {len(sides)} portraits, score min {min(sides)[0]:.4f}, avance min {min(x[1] for x in sides):.4f}')
        for name in ('home','home-large'):
            print('Bannière',name,round(banner(args.tour/f'{name}.png'),4))
    if args.replays:
        for group,res in playthroughs(args.replays):
            stats.setdefault(group,[]).append(res)
    for path in args.menus or ():
        # MenuTour starts as Veil Reaper, then fills the remaining three seats.
        group='MenuTour '+path.name
        group_tests=[compare(path/'solo.png',7,519,73,562,562,move=True)]
        group_tests.extend(compact(path/f'{name}.png',7,1174,17,73)
                           for name in ('join','filtered','empty'))
        for shot,seats in [('host',(7,)),('full',(7,1,2,3))]:
            for i,hero in enumerate(seats):
                group_tests.append(compare(path/f'{shot}.png',hero,93+369*i,240,307,307,move=True))
        stats.setdefault(group,[]).extend(group_tests)
        scenes=[banner(path/f'{name}.png',True) for name in ('display','pause','modes')]
        print('Affichage',path.name,len(scenes),'vues, score min',round(min(scenes),4))
    if args.effects:
        for group,res in effects(args.effects):
            stats.setdefault(group,[]).append(res)
    if args.lobby and args.identity:
        for group,res in launch(args.lobby):
            stats.setdefault(group,[]).append(res)
    if args.lobby:
        for group,res in duo(args.lobby):
            stats.setdefault(group,[]).append(res)
    for group,tests in stats.items():
        print(f'{group} · {len(tests)} images reconnues, erreur RVB max {max(tests)[0]:.2f}/255, '
              f'avance min {min(b for _,b in tests):.2f} sur le 2e candidat')

if __name__=='__main__':main()
