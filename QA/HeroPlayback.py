"""Relire les transitions d’un acte Windows ou éditeur enregistré par -InputSkin.

Distance dans le repère du héros pour le haut du corps. Le contrôle du
verrou de semelle utilise le monde (origine, échelle et orientation).
Une image absente de la palette est une rupture de la série.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import struct

import numpy as np

from HeroTransitions import ROOT, body


def receipt(folder,index,bones,displays=False):
    hero = index//6
    source = folder/f'{index:02}'/'Saved/BancEssai/InputProof'
    text = (source/'run.log').read_text(encoding='utf-8-sig')
    assert 'PASS Full input replay' in text and 'FAIL ' not in text
    total, = re.findall(r'^ARRIVAL (\d+) ',text,re.M)
    log, = re.findall(r'^PALETTE hero=(\d+) rows=(\d+) unseen=(\d+) ending=(\d+)$',text,re.M)
    seen,n,hidden,ending = map(int,log)
    assert seen==hero and n+hidden+ending==int(total) and 0<n<=57600
    buf = np.memmap(source/'hero.skin',mode='r',dtype='<f4')
    # 2102 was used by the first local trials, before adding world space.
    magic = int(buf[0])
    assert magic in (2102,2103,2104)
    stride=magic-2091
    extra=absent=0
    if stride==13:
        mark,=re.findall(r'^DISPLAYS extra=(\d+) hidden=(\d+)$',text,re.M)
        extra,absent=map(int,mark)
        assert n+extra+hidden+absent+ending<=66000
    raw=buf.reshape(n+extra,stride+3*bones,4)
    assert np.isfinite(raw).all()
    assert (raw[:,0,0]==magic).all() and (raw[:,0,2]==hero).all() and (raw[:,0,3]==bones).all()
    steps = raw[:,0,1].astype(int)
    assert np.array_equal(raw[:,0,1],steps)
    assert steps[0]>=1 and steps[-1]<=int(total)
    if stride==13:
        # At 60 Hz play can hold a single tick on screen for two or
        # more frames. Count those presentations for geometry, never
        # count a command twice.
        stamps=raw[:,12,:3]
        assert np.array_equal(stamps,stamps.astype(int))
        assert np.all((raw[:,12,3]>=0)&(raw[:,12,3]<=1))
        frame,render,repeat=stamps.T.astype(int)
        assert frame[0]>0 and render[0]>0 and frame[-1]<=66000
        assert np.array_equal(np.diff(frame),np.diff(render))
        delta=np.diff(frame)
        assert (delta>=1).all()
        assert np.isin(repeat,[0,1]).all() and repeat.sum()==extra
        assert (np.diff(steps)>=0).all() and (np.diff(steps[repeat==0])>0).all()
        assert np.array_equal(np.diff(steps)==0,repeat[1:]!=0)
        assert not repeat[0] and np.all(delta[np.diff(steps)<=1]==1)
        assert (delta-1).sum()<=hidden+absent
        if not displays:
            raw=raw[repeat==0]
            steps=steps[repeat==0]
    else:
        assert (np.diff(steps)>0).all()
    assert (raw[:,1:4,3]==0).all()
    keys = raw[:,5:8].reshape(len(raw),12)
    weights = raw[:,8:11].reshape(len(raw),12)
    assert np.all((weights>=0)&(weights<=1)) and np.allclose(weights.sum(axis=1),1,atol=.0001)
    assert (keys>=0).all() and (keys[weights>0]>=1).all()
    assert np.all((raw[:,4]>=0)&(raw[:,4]<=1.00001))
    return raw,stride,steps,keys,weights,hidden,ending


def soles(hero,names):
    key = f'Content/Motions/hero{hero}.sole'
    data = (ROOT/key).read_bytes()
    manifest = json.loads((ROOT/f'Art/Heroes/hero{hero}.json').read_bytes())
    assert hashlib.sha256(data).hexdigest()==manifest['outputs'][key].lower()
    assert struct.unpack_from('<i',data,8)==(2,)
    anchors=[]
    for j,who in enumerate(('foot.L','foot.R')):
        index,*points = struct.unpack_from('<i6f',data,12+28*j)
        assert names[index]==who
        anchors.append([points[:3]+[1],points[3:]+[1]])
    return np.array(anchors)


def sample(folder,index):
    hero=index//6
    names,pivots=body(hero)
    raw,stride,steps,keys,*_=receipt(folder,index,len(names),displays=True)
    primary=raw[:,12,2]==0 if stride==13 else np.ones(len(steps),bool)
    ticks=steps[primary]
    actions=raw[primary,4]
    basis=raw[:,1:4,:3].astype(float)
    scale=np.linalg.norm(basis[:,0],axis=1)
    assert np.all((scale>0)&(scale<500))
    axes=basis/scale[:,None,None]
    assert np.max(abs(axes @ axes.transpose(0,2,1)-np.eye(3)))<1.e-5
    ids=[names.index(n) for n in ('hand.L','hand.R','head','foot.L','foot.R')]
    matrices=raw[:,stride:].reshape(len(steps),len(names),3,4)[:,ids]+raw[:,None,1:4,:]
    pos=matrices @ pivots[ids][None,:,:,None]
    rig=(axes[:,None].transpose(0,1,3,2) @ pos)[...,0]/scale[:,None,None]
    # Keep the per-step rows comparable with recordings which
    # preceded the display counter. Report per-frame results below.
    diffs=1000*np.linalg.norm(np.diff(rig[primary],axis=0),axis=-1)
    wrists=diffs[:,:2].max(1)
    adjacent=np.diff(ticks)==1
    fire=(actions[1:,1]==1)&(actions[:-1,1]<1)&adjacent
    bare=fire&(actions[:-1,0]==0)
    cancelled=adjacent&(actions[:-1,0]>.01)&(actions[1:,0]==0)&(actions[1:,1]==0)
    landing=adjacent&(actions[1:,2]<=.05)&(actions[:-1,2]>.05)
    assert fire.any()
    assert np.isin(keys[primary,3][1:][fire].round(3),[9,21] if hero==5 else [9]).all()
    values=[]
    def keep(name,data,valid,labels=ticks):
        ids=np.flatnonzero(valid)
        if not len(ids):
            return
        block=data[ids]
        assert np.isfinite(block).all()
        worst=int(labels[1:][ids[np.argmax(block)]])
        percentiles=np.percentile(block,[50,95,99,99.9,100])
        values.append((name,len(ids),*(float(x) for x in percentiles),worst))

    keep('Poignets',wrists,adjacent)
    keep('Départ sans préparation',wrists,bare)
    keep('Départ préparé',wrists,fire&~bare)
    keep('Préparation interrompue',wrists,cancelled)
    keep('Tête',diffs[:,2],adjacent)
    # Yaw changes the local coordinates of a stationary foot.
    # Preserve world axes here but take out translation to compare
    # measurements even when the earlier receipt lacks an origin.
    boot=pos[:,3:,:,0]/scale[:,None,None]
    change=1000*np.linalg.norm(np.diff(boot[primary],axis=0),axis=-1).max(1)
    keep('Chevilles hors translation',change,adjacent)
    keep('Reprise après esquive',change,landing)
    if stride==13:
        adjacent=np.diff(raw[:,12,0])==1
        speed=1000*np.linalg.norm(np.diff(rig,axis=0),axis=-1)
        drift=1000*np.linalg.norm(np.diff(boot,axis=0),axis=-1)
        keep('Poignets par image',speed[:,:2].max(1),adjacent,steps)
        keep('Tête par image',speed[:,2],adjacent,steps)
        keep('Chevilles par image',drift.max(1),adjacent,steps)
        keep('Images en suspension',speed[:,:2].max(1),adjacent&~primary[1:],steps)
        # A fired weapon takes priority. Without a target, the preview
        # can retrace the gesture but cannot rise or start on its own.
        request,swing=raw[:,4,0],raw[:,4,1]
        shown=raw[:,12,3]
        assert np.all(shown[swing>0]==0)
        primed=(swing==0)&(request>0)
        assert np.allclose(request[primed],shown[primed],atol=1e-6)
        returning=adjacent&(swing[1:]==0)&(request[1:]==0)
        assert np.all(np.diff(shown)[returning]<=1.e-6)
        retreat=returning&(shown[:-1]>0)
        again=adjacent&(swing[1:]==1)&(shown[:-1]>0)&(request[:-1]==0)
        keep('Relâchement',speed[:,:2].max(1),retreat,steps)
        keep('Reprise pendant le relâchement',speed[:,:2].max(1),again,steps)
    if stride>=12:
        flags=raw[:,11,3].astype(int)
        assert np.array_equal(raw[:,11,3],flags) and ((flags>=0)&(flags<=7)).all()
        locked=(flags[:,None] & np.array([1,2]))!=0
        pairs=locked[1:]&locked[:-1]
        reset=(flags[1:]&4)!=0
        same=pairs&(adjacent&~reset)[:,None]
        world=(matrices[:,3:].astype(float) @ soles(hero,names)[None].transpose(0,1,3,2))*.01
        world+=raw[:,None,11,:3,None]
        slide=1000*np.linalg.norm(np.diff(world,axis=0),axis=2).max(axis=-1)
        for j,side in enumerate(('G','D')):
            assert same[:,j].sum()>100
            keep('Appui '+side,slide[:,j],same[:,j],steps)
            keep('Recalage '+side,slide[:,j],pairs[:,j]&adjacent&reset,steps)
            keep('Hors champ '+side,slide[:,j],pairs[:,j]&~adjacent,steps)
    return ticks,actions,values


def report(folder,indices,before=None,check=False):
    table=[]
    for i in indices:
        ticks,actions,rows=sample(folder,i)
        prior={}
        if before is not None:
            initial,original,old=sample(before,i)
            if not np.array_equal(initial,ticks) or not np.array_equal(actions[:,:3],original[:,:3]):
                raise ValueError(f'{i} · pas ou commandes différents')
            prior={name:(n,mm,step) for name,n,*_,mm,step in old}
        if check and not all(any(row[0]=='Appui '+s for row in rows) for s in ('G','D')):
            raise ValueError(f'{i} · témoin sans coordonnées monde')
        for name,count,*mm,step in rows:
            if check and name.startswith('Appui ') and mm[-1]>.1:
                raise ValueError(f'{i} · {name} au pas {step} · glissement {mm[-1]:.4f} mm')
            ref=prior.get(name)
            if ref and not name.startswith(('Appui ','Recalage ','Hors champ ')):
                assert count==ref[0]
            table.append([i,i//6,name,count,*[round(x,5) for x in mm],step,
                          round(ref[1],5) if ref else '',ref[2] if ref else ''])
    for key in dict.fromkeys(r[2] for r in table):
        group=[r for r in table if r[2]==key]
        top=max(group,key=lambda r:r[8])
        previous=max((r[-2] for r in group if r[-2]!=''),default='')
        print(f'{key:28s} {sum(r[3] for r in group):8} pas, max {previous or "—"} → {top[8]} mm · partie {top[0]}, pas {top[9]}')
    return table


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('folder',type=Path)
    p.add_argument('--before',type=Path)
    p.add_argument('--indices',type=int,nargs='+',choices=range(54),default=list(range(54)))
    p.add_argument('--tsv',type=Path)
    p.add_argument('--check',action='store_true')
    a=p.parse_args()
    if len(set(a.indices))!=len(a.indices):
        p.error('Relecture en double')
    output=report(a.folder,sorted(a.indices),a.before,a.check)
    if a.tsv:
        if (ROOT/'Local').resolve() not in a.tsv.resolve().parents:
            raise ValueError('Placer la trace sous Local')
        with a.tsv.open('x',encoding='utf8',newline='') as sink:
            writer=csv.writer(sink,delimiter='\t',lineterminator='\n')
            writer.writerow('Partie Héros Mesure Pas Médiane P95 P99 P999 Maximum PirePas AvantMaximum AvantPas'.split())
            writer.writerows(output)
