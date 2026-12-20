"""Vérifier des prises Windows par pas de simulation, séparément du contrôle des sources.

QA/Motion.ps1 -Mode Batch -Path Current avec successivement -HeroActions,
-HeroCombat puis -HeroCombat -Carnage. -Mode Combat -Case H5 suffit pour le dernier.
"""
import argparse
from collections import defaultdict
import csv
import math
from pathlib import Path
import re

NAMES=('idle','walk','run','attack','cast','skill','guard','dodge','hit','death','rise','cast.carnage')
HERO=1<<32
# Cooldowns of the approved weapon families, in milliseconds. A silent
# release needs a prior voice still inside the gate, never an arbitrary quota.
ATTACK_GATE=(158,175,143,180,170,140,173,180,193)

def check(ok,msg):
    if not ok:raise ValueError(msg)

class Take:
    def __init__(self,folder,h,combat,mode='Current'):
        self.h=h
        self.where=f'{folder.name} H{h} {mode}'
        file=folder/f'H{h}-{mode}.csv'
        body=file.with_suffix('.log').read_text(encoding='utf-8-sig')
        self.require(f'MOTION case={h} ' in body and f'combat={int(combat)}' in body and
                     f"legacy={int(mode=='Legacy')}" in body and 'FAIL ' not in body and
                     'PASS Motion trace integrity' in body and 'failed=0' in body,'session incomplète')
        if combat:self.require('PASS Motion combat events' in body,'combat absent')
        with file.open(encoding='utf-8-sig',newline='') as src:
            data=list(csv.DictReader(src))
        self.require(f'MOTION trace={len(data)} overflow=0 invalid=0' in body,'chronologie tronquée')
        self.sets=defaultdict(set)
        self.poses={}
        self.gaps=[]
        self.grip=[]
        self.flight=[]
        self.clips=defaultdict(dict)
        self.support=[tuple(abs(float(v)) for v in s) for s in re.findall(
            r'SOLE group=1 [^\n]+ pairs=[1-9]\d* slip_mm_s=([-\d.]+) below_mm=([-\d.]+) above_mm=([-\d.]+)',body)]
        previous=-1
        for e in data:
            t,kind,a,i,v=int(e['tick']),e['kind'],int(e['actor']),int(e['id']),float(e['value'])
            self.require(previous<=t<=360 and math.isfinite(v),'pas ou valeur invalide')
            previous=t
            if kind in ('model','gesture','pose','grip','nock','flight') and a!=HERO:continue
            self.sets[kind,i].add(t)
            if kind=='grip':self.grip.append((v,t))
            if kind=='nock':self.gaps.append((v,t))
            if kind=='flight':self.flight.append((v,t))
            if kind!='pose':continue
            model,clip=divmod(i,100)
            self.require(model==h and 0<=clip<(12 if h==5 else 11),f'{i} mauvais héros ou action')
            count=(90,32,20,32 if h==5 else 20,60 if h==5 else 30,25,20,15,12,30,30,60)[clip]
            sample=1+(v-1)/(2 if (h==2 and clip==3) or clip==11 else 1)
            self.require(1<=sample<=1.0001+count and (t,clip) not in self.poses,f'{t} échantillon {clip} {sample}')
            self.poses[t,clip]=self.clips[clip][t]=sample
        self.fires=sorted(self.sets['fx',0])
        self.powers=sorted(self.sets['fx',6])
        self.skills=sorted(self.sets['gesture',3])
        self.require(self.fires and len(self.powers)==1 and len(self.skills)==1,'séquence incomplète')
        if mode=='Legacy':
            self.require(not self.poses,'témoin avec poses')
            return
        self.require(self.sets['model',h] and self.support,'modèle ou appuis absents')
        begin=int(combat)
        self.require({t for t,_ in self.poses}==set(range(begin,360+begin)),'pas sans pose')
        self.require(max(max(s) for s in self.support)<.1,f'appui {self.support}')

    def require(self,test,reason):
        check(test,f'{self.where} · {reason}')

    def contact(self,t,i,want):
        got=self.poses.get((t,i))
        self.require(got is not None and abs(got-want)<.0002,
                     f'{NAMES[i]} pas {t}, image {got} attendue {want}')

    def verify(self,combat,carnage=False):
        h=self.h
        if combat:
            self.require(self.sets['gesture',1]==set(self.fires),'geste tir')
            self.require(self.sets['gesture',2]==set(self.powers),'geste pouvoir')
            self.require(self.powers==[88] and self.skills==[191],'horloge pouvoir ou technique')
            self.require(self.sets['fx',5]=={245},'esquive')
            last=-1000
            played=self.sets['voice',89+h]
            self.require(played<=set(self.fires),'son d’arme sans attaque')
            for now in self.fires:
                dt=1000*(now-last)/60
                if dt<ATTACK_GATE[h]:
                    self.require(now not in played,'double son sous verrou')
                    self.require(now in self.sets['voice',5] or now in self.sets['voice',1],
                                 'réarmement sans retour audible')
                    print(f'H{h} pas {now}, {dt:.2f} ms < {ATTACK_GATE[h]} ms, rappel filtré')
                else:
                    self.require(now in played,f'son d’arme absent au pas {now}')
                    last=now
        else:
            self.require(self.fires==[115,283,304] and self.powers==[200] and self.skills==[314],
                         'script des gestes')
            self.require(set(self.clips)==set(range(11)),f'actions {sorted(self.clips)}')
            for t,i in ((0,0),(12,6),(51,1),(98,2),(134,8),(163,9),(183,10),(235,7),(359,0)):
                self.require((t,i) in self.poses,f'absence de {NAMES[i]} au pas {t}')
            for i in (7,9,10):
                values=list(self.clips[i].values())
                self.require(max(values)>min(values)+1 and values==sorted(values),f'sens {NAMES[i]}')
        for n,t in enumerate(self.fires):self.contact(t,3,21 if h==5 and n%2 else 9)
        self.contact(self.skills[0],5,11)
        t=self.powers[0]
        if h==5:
            i,step=(11,15) if carnage else (4,20)
            for offset in range(119):
                self.contact(t+offset,i,1+.5*offset)
            self.require((t+119,i) not in self.poses,'Festin déborde')
            self.require((4 if carnage else 11) not in self.clips,'mauvaise prise du Festin')
            for delta in range(0,120,step):self.contact(t+delta,i,1+delta*.5)
        else:self.contact(t,4,13)
        if h==2:
            for name,start in [('grip',3),('nock',7)]:
                expected={t for t,v in self.clips[3].items() if start<=v<9 and t not in self.sets['flight',2]}
                self.require(expected and expected<=self.sets[name,2],f'contrôle {name} incomplet')
            self.require(self.grip and max(self.grip)[0]<.1,f'doigts mm {max(self.grip,default=None)}')
            self.require(self.gaps and max(self.gaps)[0]<.1,f'encoche mm {max(self.gaps,default=None)}')
            self.require(self.flight and max(self.flight)[0]==0 and set(self.fires)<=self.sets['flight',2],
                         'double flèche')
        return set((h,i) for i in self.clips)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--combat',type=Path,required=True)
    p.add_argument('--actions',type=Path,required=True)
    p.add_argument('--carnage',type=Path,required=True)
    p.add_argument('--legacy',action='store_true')
    a=p.parse_args()
    visited=set()
    shots=sounds=phases=0
    for h in range(9):
        posed=Take(a.actions,h,False)
        real=Take(a.combat,h,True)
        visited.update(posed.verify(False),real.verify(True))
        if a.legacy:
            old=Take(a.combat,h,True,'Legacy')
            real.require((real.fires,real.powers,real.skills)==(old.fires,old.powers,old.skills),
                         'chronologie différente entre les deux rendus')
        recorded=len(real.sets['voice',89+h]&set(real.fires))
        shots+=len(real.fires)
        sounds+=recorded
        change=sum(1 for (t,c) in posed.poses if (t-1,c) not in posed.poses and t)
        phases+=change
        print(f'H{h} · 11 gestes · {change} entrées de couche · {len(real.fires)} tirs · {recorded} sons au même pas')
        if h==2:
            print(f'  écart doigts maximal {max(real.grip+posed.grip)[0]:.5f} mm, encoche {max(real.gaps+posed.gaps)[0]:.5f} mm, '
                  f'{len(real.flight+posed.flight)} poses sans flèche de studio après tir')
    fast=Take(a.carnage,5,True)
    visited.update(fast.verify(True,True))
    check(len(visited)==100,'prise manquante')
    print(f'OK 100 actions · {phases} entrées · {shots} tirs ({sounds} voix) · 9 pouvoirs · 9 techniques · 6 et 8 frappes')
    print('Couverture des couches et des contacts soumis au rendu. La perception du geste et du son reste à examiner.')

if __name__=='__main__':main()
