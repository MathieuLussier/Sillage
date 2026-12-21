"""Compare the fork at the same simulation step in two private editor studies.

Only measure the rendered pointer and text colours in the 1600 x 900 HUD.
Neither the colour test nor the number of meshes proves comprehension.
"""
import argparse
import json
import re
import numpy as np
from PIL import Image
from ChapterViews import SCENES, report
from JourneyProof import ROOT, insist


def study(case):
    insist(re.fullmatch(r'[\w-]+',case) and (SCENES/case).resolve().parent==SCENES.resolve(),'study name')
    data=json.loads((SCENES/case/'Index.json').read_text('utf8'))
    manifest=data['manifest']
    insist(manifest['editor'] and data['scope']=='injected' and not manifest['exercise']
           and not manifest['legacy'] and data==report(case),'unmatched preview')
    return data


def present(record):
    # The director remains on site zero until the first cue. MotionCompany
    # places the other three heroes on a 1.85 m by 1.90 m rectangle.
    shot=record['takes']['trace']
    actors=int(shot['seen']['actors'])
    insist(shot['age']==32 and actors in (1,4),'unexpected camera for trail')
    guardian=int(record['name'].split('-B')[1])
    positions=[(j%2*1.85,j//2*1.9) for j in range(actors)]
    motifs=(ROOT/'Source/Sillage/ChapterSigns.inl').read_text('utf8')
    pairs=re.findall(r'^\s*\{(-?\d+\.\d+),(-?\d+\.\d+),',motifs,re.M)
    insist(len(pairs)==72 and 1<=guardian<=12,'inlay table')
    distances=[]
    for along,across in pairs[(guardian-1)*6:guardian*6]:
        x,y=4.36+float(along),float(across)
        distances.append(min(((x-a)**2+(y-b)**2)**.5 for a,b in positions))
    insist(min(abs(d-1.46) for d in distances)>.0001,'ambiguous trail edge')
    submitted=sum(d>=1.46 for d in distances)
    insist(submitted==int(shot['seen']['trace']) and submitted>=4 and shot['seen']['ground']=='1',
           record['name']+' trace does not match the party')
    return submitted


def measure(record):
    take=record['takes']['trace']
    present(record)
    with Image.open(ROOT/take['path']) as image:
        insist(image.size==(1600,900),'camera')
        rgb=np.asarray(image)[161:422,430:1181,:3]
    yy,xx=np.indices(rgb.shape[:2])
    xx+=430
    yy+=161
    # Distinct full-opacity inks of the two arrows, including the
    # reduced-motion setting. Ignore the teammate panel and HUD edges.
    result={}
    for label,side,ink in (('left',-1,(132,215,202)), ('right',1,(238,197,125))):
        dot=np.all(rgb==np.array(ink,dtype=np.uint8),axis=-1)
        distance=(xx-800)*side
        active=dot&(distance>0)
        centre=active&(distance<199)
        inner=active&(distance>=199)&(distance<=360)
        # The label is centred 41 px above the ring. Its vertical
        # position depends on the bearing of the chosen path.
        height=width=0
        caption=pointer=0
        if inner.any():
            low,high=np.percentile(yy[inner],[2,98])
            split=(low+high)/2
            height=int(high-low)
            width=int(np.ptp(xx[inner]))
            caption=int((inner&(yy<split)).sum())
            pointer=int((inner&(yy>=split)).sum())
        result[label]=dict(centre=int(centre.sum()),bank=int(inner.sum()),
            caption=caption,pointer=pointer,width=width,height=height)
    return result


def compare(old,current):
    source=study(old)
    target=study(current)
    profile=source['manifest'].copy()
    new=target['manifest'].copy()
    past,now=profile.pop('hash'),new.pop('hash')
    insist(past!=now and profile==new and source['count']==target['count'],'camera or controls changed')
    changes=[]
    for a,b in zip(source['images'],target['images'],strict=True):
        case=b['name']
        for key in ('name','act','seed','plan','contact'):
            insist(a[key]==b[key],case+' different course')
        insist(a['takes'].keys()==b['takes'].keys(),case+' different phases')
        for phase,take in b['takes'].items():
            for key in ('age','state','seen'):
                insist(a['takes'][phase][key]==take[key],case+' changed state '+phase+' '+key)
        previous,observed=measure(a),measure(b)
        diffs=[name for name,v in b['takes'].items() if v['sha256']!=a['takes'][name]['sha256']]
        print(case,'changed image bytes',','.join(diffs),'ink',previous,'=>',observed)
        insist('trace' in diffs and 'omen' in b['takes'],case+' fork or neighbour missing')
        for side in previous:
            x,y=previous[side],observed[side]
            insist(x['centre']>100 and y['centre']<x['centre']//8 and y['bank']>100
                   and min(y['caption'],y['pointer'])>20 and y['width']>40 and y['height']>38,
                   case+' sign position '+side)
        changes.append(dict(scene=case,before=previous,after=observed,changed=diffs))
    print('PASS',len(changes),'staged crossings with expected marks and two signs. No human judgement.')
    return changes


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('before')
    parser.add_argument('after')
    args=parser.parse_args()
    compare(args.before,args.after)
