"""Read a paid halt at the A01 limit and replay it from an isolated copy.

No chapter handoff or victory is possible in this trial. Compare the complete
pair of account files to the atomic observations and to a second process.
"""
import argparse
import hashlib
import json
import os
import re

from JourneyBooks import pair
from JourneyForge import replay
from JourneyProof import CASES, inspect, insist
from JourneyRecovery import SIDECARS
from JourneySteps import archive, equipment, run_state, snapshots


def isolated(case):
    home=(CASES/case).resolve()
    insist(re.fullmatch(r'A01-Borne[\w-]+',case) and home.parent==CASES.resolve() and
           home.name==case,'reserved first-act study')
    return home


def boundary(case):
    root=isolated(case)
    person,=inspect(case,1,1,False,True,True)['people']
    session,=person['engine']['logs']
    visit,=person['visits']
    insist(session['session']['stage']==1 and not visit['resume'] and not visit['noEdit']
           and person['haltReads']==1 and not person['victory'] and len(person['parcels'])==4,
           'first paid stop only')
    audit=archive(case,1,True)
    books=snapshots(root)
    insist(not audit['missing'] and len(books)==books[-1].serial,'unobserved writes')
    old,last=pair(root/'Saved/BancEssai')
    insist([old.digest,last.digest]==[b.digest for b in books[-2:]],'wrong alternates')
    stops=[b for b in books if b.cleared]
    bank=stops[0]
    prior=books[bank.serial-2]
    insist(not prior.cleared and prior.active and prior.act==1 and prior.game==bank.game and
           not prior.inventory and not prior.lots and not bank.reward,'earlier receipt or outstanding choice')
    insist(bank.lots[1][:2]==(bank.game,0) and not bank.lots[1][4] and bank.kills==bank.mastery[bank.hero]
           and bank.credited==(bank.kills,bank.purse[0]) and bank.profile==(bank.purse[0],0,0,0),
           'first personal receipt')
    bank.origin(bank.seed,0)
    deltas=[(a,b) for a,b in zip(stops,stops[1:]) if a.profile!=b.profile]
    insist(len(deltas)==1,'expected one purchase')
    before,after=deltas[0]
    charge=before.profile[0]-after.profile[0]
    paid=person['paid'][1]
    copy=int(paid['serial'])
    insist(charge==int(paid['cost']) and after.revision==before.revision+1
           and before.inventory==bank.inventory and copy==bank.copies[1,4].serial,'payment or item')
    expected=dict(before.inventory)
    expected[copy]=replay(expected[copy],before.revision,charge)
    for b in stops:
        insist(b.active and b.act==b.cleared==1 and b.game==bank.game and b.copies==bank.copies and
               b.progress==bank.progress and b.journal==bank.journal and b.cooldowns==bank.cooldowns and
               b.kit==bank.kit and b.credited==bank.credited and b.mastery==bank.mastery and
               b.inventory==(expected if b.serial>=after.serial else bank.inventory),'unfrozen halt')
    last.origin(last.seed,0,(copy,))
    ready=last.outfits[1]
    equipment(last,ready)
    insist(last.lots[1][4]==3 and ready[0]==last.hero_talents!=last.talents and
           copy in ready[3] and copy not in last.worn,'unconfirmed proposal or premature application')
    return last,dict(case=case,session=session['session'],writes=len(books),receipt=run_state(bank),
                     copy=copy,charge=charge,paidAt=after.serial,ready=run_state(last),
                     proposedTree=ready[0],proposedGear=ready[3],victory=False)


def clone(case,target):
    root=isolated(case)
    other=isolated(target)
    insist(not other.exists() and root!=other and os.environ.get('SILLAGE_QA_LOCAL')=='1','new isolated copy only')
    _,info=boundary(case)
    paths=[*root.glob('UE-*.log'),*root.glob('Module-*.json'),*root.glob('Trace-*.log*'),
           *root.glob('Windows-*.json')]
    bench=root/'Saved/BancEssai'
    paths.extend(bench/k for k in ('A.sav','B.sav','run.log',*SIDECARS) if (bench/k).is_file())
    insist(all(path.resolve()==path and path.is_relative_to(root) for path in paths),'link outside source')
    other.mkdir(exist_ok=False)
    (other/'Saved/BancEssai').mkdir(parents=True)
    digests={}
    for path in paths:
        rel=path.relative_to(root)
        raw=path.read_bytes()
        with (other/rel).open('xb') as out:
            out.write(raw)
        insist((other/rel).read_bytes()==raw,'copy mismatch')
        digests[rel.as_posix()]=hashlib.sha256(raw).hexdigest()
    with (other/'Source.json').open('x',encoding='utf8') as out:
        json.dump(dict(reference=info,files=digests),out,indent=2)
    return dict(source=case,target=target,files=digests)


def confirm(case,target):
    prior,info=boundary(case)
    other=isolated(target)
    source=json.loads((other/'Source.json').read_text('utf8'))
    insist(json.loads(json.dumps(info))==source['reference'],'different initial party')
    for rel,digest in source['files'].items():
        path=(isolated(case)/rel).resolve()
        insist(path.is_relative_to(isolated(case)) and hashlib.sha256(path.read_bytes()).hexdigest()==digest,
               'source changed')
    person,=inspect(target,1,1,False,True,True)['people']
    first,second=person['visits']
    insist(not first['resume'] and second['resume'] and second['noEdit'] and not person['victory']
           and person['haltReads']==2 and person['returns']==1 and len(person['paid'])==1
           and len(person['parcels'])==4 and not person['rests'],'replayed purchase or departure')
    _,now=pair(other/'Saved/BancEssai')
    for field in ('game','seed','act','cleared','active','profile_core','progress','journal','cooldowns',
                  'kit','perks','passives','credited','purse','mastery','hero_talents','trees','active_copies'):
        insist(getattr(now,field)==getattr(prior,field),'changed at cold stop '+field)
    insist(now.signature()==prior.signature() and now.serial>=prior.serial,'changed receipts')
    return dict(source=info,reopened=run_state(now),visits=person['visits'],copies=person['parcels'],
                sessions=person['engine']['logs'],victory=False)


def prepare(case, target):
    """Keep the old module logs in their own directory, even in one editor."""
    base=isolated(case)
    root=isolated(target)
    insist(re.fullmatch(r'A01-Borne\d+',case) and re.fullmatch(case+r'Suite[a-zA-Z0-9]*',target) and
           not root.exists() and os.environ.get('SILLAGE_QA_LOCAL')=='1','new isolated second stage')
    book,info=boundary(case)
    folder=base/'Saved/BancEssai'
    dest=root/'Saved/BancEssai'
    root.mkdir(exist_ok=False)
    dest.mkdir(parents=True)
    files={}
    for k in ('A.sav','B.sav',*SIDECARS):
        path=folder/k
        if path.is_file():
            insist(path.resolve()==path and path.is_relative_to(base),'outside reference')
            raw=path.read_bytes()
            with (dest/k).open('xb') as out:
                out.write(raw)
            files[k]=hashlib.sha256(raw).hexdigest()
            insist((dest/k).read_bytes()==raw,'different snapshot')
    proof=dict(source=case,target=target,reference=info,files=files,seed=book.seed)
    with (root/'StageOne.json').open('x',encoding='utf8') as stream:
        json.dump(proof,stream,indent=2)
    return proof


def transition(source,target,previous,build):
    """Allow exactly the A01 -> A02 handoff, keeping the two kinds of
    evidence separate. No profile or arbitrary package chooses a stage."""
    insist(previous['stage']==1 and previous['players']==1 and not previous['delay'] and
           not previous['explore'] and build['published']==2,'wrong source or target chapter')
    original=previous.get('windows','')
    if build['editor'] is True:
        insist(not original and not build['package'] and build['stage']==2 and
               build['hash']==previous['module'] and not list(source.glob('Windows-*.json'))
               and not list(target.glob('Windows-*.json')),'different editor study')
        return 'editor study'
    insist(build['editor'] is False and build['stage']==0 and original and build['package'] and
           original!=build['package'] and build['hash']!=previous['module'],'mixed environments or same package')
    from ChapterPackage import check
    for folder,stage,version,digest,code in (
        (source,1,'2.0.0-alpha.26',previous['module'],original),
        (target,2,'2.0.0-alpha.27',build['hash'],build['package'])):
        manifests=list(folder.glob('Windows-*.json'))
        insist(len(manifests)==1 and manifests[0].resolve().parent==folder,'one Windows manifest per stage')
        index=manifests[0]
        module=index.with_name(index.name.replace('Windows-','Module-',1))
        insist(module.resolve()==module and module.is_file() and check(index,digest,stage,version)==code,
               'wrong package, version or catalogue at handoff')
        visit=json.loads(module.read_text('utf-8-sig'))
        insist(visit['editor'] is False and visit['stage']==0 and visit['published']==stage
               and visit['players']==1 and not visit['quick'] and not visit['delay'] and not visit['explore']
               and not visit['vault'] and visit['seed']==build['seed'] and visit['hash']==digest
               and visit['package']==code and visit['resume']==visit['keep']==(stage==2),
               'unexpected options for migration')
    return 'Windows A01 to A02'


def initial(target):
    """Called before the observer exposes its ready file."""
    root=isolated(target)
    proof=json.loads((root/'StageOne.json').read_text('utf8'))
    case=proof['source']
    insist(re.fullmatch(r'A01-Borne\d+',case) and re.fullmatch(case+r'Suite[a-zA-Z0-9]*',target)
           and proof['target']==target,'not a copy for this trial')
    folder=root/'Saved/BancEssai'
    names=proof['files']
    insist(set(names)=={f.name for f in folder.iterdir()} and
           {'A.sav','B.sav'}<=set(names)<={'A.sav','B.sav',*SIDECARS},'unexpected files')
    for k,sha in names.items():
        for path in (folder/k,isolated(case)/'Saved/BancEssai'/k):
            insist(path.resolve()==path and hashlib.sha256(path.read_bytes()).hexdigest()==sha,
                   'initial copy mismatch')
    _,book=pair(folder)
    build=json.loads((root/'Etapes/Build.json').read_text('utf-8-sig'))
    ref=proof['reference']
    insist(build['seed']==proof['seed']==book.seed and ref['ready']['sha256']==book.digest and
           book.active and book.cleared==book.act==1,'different seed or boundary state')
    transition(isolated(case),root,ref['session'],build)
    if not build['editor']:
        _,original=boundary(case)
        insist(json.loads(json.dumps(original))==ref,'different source at package migration')
    return book.serial


def crossed(case,target):
    """Replay on one editor module or across the two prescribed packages.
    Reject an injected chapter, accelerated play or a missing first write."""
    from JourneyBooks import draw
    from JourneyProof import account, engine_rows
    from JourneySteps import prefix, vital_transition
    root=isolated(target)
    proof=json.loads((root/'StageOne.json').read_text('utf8'))
    ready,info=boundary(case)
    insist(proof['source']==case and proof['target']==target and proof['seed']==ready.seed and
           json.loads(json.dumps(info))==proof['reference'],'original changed')
    for k,sha in proof['files'].items():
        path=isolated(case)/'Saved/BancEssai'/k
        insist(k in ('A.sav','B.sav',*SIDECARS) and hashlib.sha256(path.read_bytes()).hexdigest()==sha,
               'original altered')
    build=json.loads((root/'Etapes/Build.json').read_text('utf-8-sig'))
    insist(ready.seed==build['seed'],'wrong observer seed')
    scope=transition(isolated(case),root,info['session'],build)
    allrows=[]
    sessions=[]
    for stage,home in enumerate((isolated(case),root),1):
        short=(home/'Saved/BancEssai/run.log').read_text('utf-8-sig').splitlines()
        rows,metadata=engine_rows(home,1,short)
        log,=metadata['logs']
        bound=log['session']
        module,pack=(info['session']['module'],info['session'].get('windows','')) if stage==1 else (
                     build['hash'],build['package'])
        insist(bound['stage']==stage and bound['players']==1 and bound['module']==module
               and not bound['delay'] and not bound['explore'] and bound.get('windows','')==pack,
               'wrong transition sequence')
        sessions.append(log)
        allrows.extend(rows)
    insist(sessions[0]['session']['visit']!=sessions[1]['session']['visit'],'duplicated visit')
    result=account(allrows,2,False,True)
    first,second=result['visits']
    insist(not first['resume'] and not first['noEdit'] and second['resume'] and second['noEdit']
           and not result['victory'] and result['returns']==1 and result['haltReads']==3 and
           list(result['rests'])==[1] and list(result['paid'])==[1] and len(result['parcels'])==8,
           'wrong number of receipts, charges or departures')
    books=snapshots(root)
    prefix(ready,books[0])
    prior,last=pair(root/'Saved/BancEssai')
    insist([b.serial for b in books]==list(range(ready.serial+1,last.serial+1)) and
           [prior.digest,last.digest]==[b.digest for b in books[-2:]],'missing write')
    entry=next(b for b in books if b.act==2)
    for b in books:
        insist((b.region,b.guardian)==draw(b.seed,b.act,2)[:2],'redrawn map')
        equipment(b,b.kit)
        if b.serial<=entry.serial:
            insist(b.profile_core==ready.profile_core and b.signature()==ready.signature()
                   and b.credited==ready.credited and b.journal==ready.journal
                   and b.progress[:4]==ready.progress[:4] and b.cooldowns==ready.cooldowns,
                   'free effect or changed receipt at handoff')
    insist(entry.kit==ready.outfits[1] and entry.talents==ready.hero_talents!=ready.talents and
           info['copy'] in entry.worn and entry.cleared==1 and entry.active,'old configuration')
    vital_transition(ready,entry)
    from JourneyControls import casts_for
    casts=casts_for(rows,books,(2,))
    insist(len(casts)==1 and last.active and last.act==last.cleared==2 and
           set(last.lots)=={1,2} and last.kit==entry.kit and
           last.inventory[info['copy']]==entry.inventory[info['copy']] and
           all(last.inventory[k]==v for k,v in ready.inventory.items()),'missing combat or second halt')
    last.origin(last.seed,0,(info['copy'],))
    return dict(source=case,target=target,scope=scope,sessions=sessions,writes=len(books),prepared=run_state(ready),
                first=run_state(entry),active=casts[0],halt=run_state(last),lots=last.summary(),
                cost=info['charge'],proposal=info['proposedGear'],departures=result['rests'],victory=False)


def first_images(case):
    from ChapterSeeds import draw
    from JourneyControls import halt_actions,performance,stamp,tagged
    from JourneyProof import engine_rows,fields
    from JourneyScenes import png
    root=isolated(case)
    bench=root/'Saved/BancEssai'
    end,info=boundary(case)
    short=(bench/'run.log').read_text('utf-8-sig').splitlines()
    rows,origin=engine_rows(root,1,short)
    log,=origin['logs']
    entries=tagged(rows,'ENTRY')
    world,=entries
    actual=(end.region,end.guardian)
    expected=draw(end.seed,1,1)
    insist(actual==expected[:2]==(int(world['region']),int(world['guardian'])) and
           info['session']==log['session'] and info['session']['players']==1 and
           not info['session']['explore'] and not info['session']['delay'],'unexpected itinerary')
    shots={}
    for i,line in enumerate(rows):
        if not line.startswith('CAPTURE '):
            continue
        key=line.split()[1]
        insist(re.fullmatch(r'A[01]-[a-z]+',key) and key not in shots,'invalid image or second act')
        event=fields(line)
        shots[key]=dict(**png(bench,key,(1600,900)),line=i,frame=int(event['frame']),page=int(event['page']))
    profile,actions=halt_actions(rows,1,True,shots,first_only=True)
    insist(profile['controls']=='4' and len(shots)==len(actions),'missing current controls')
    order=['A0-home','A0-start']+['A1-'+label for label in
        ('opening','trace','sign','entry','arena','first','second','fall','salute','stop','prepared')]
    pages=[0,1]+[8]*7+[27]*4
    insist([shots[k]['page'] for k in order]==pages and all(
        shots[x][key]<shots[y][key] for x,y in zip(order,order[1:]) for key in ('line','frame')),
        'gesture, sign, or premature departure')
    clues=tagged(rows,'OMEN')
    phases=tagged(rows,'VISIBLE')
    insist([int(c['kind']) for c in clues]==[1,2] and
           all(int(c['pieces'])>=4 and c['act']=='1' for c in clues) and
           stamp(clues[0]['t'])<stamp(clues[1]['t']) and clues[0]['site']=='0' and int(clues[1]['site'])>0,
           'two prior signs')
    insist([int(v['phase']) for v in phases]==[0,1] and all(int(v['shapes'])>0 and float(v['due'])>0
           and v['act']=='1' and v['display']==v['confirmed'] for v in phases),'missing movement')
    drop,=tagged(rows,'CURTAIN')
    salute,=tagged(rows,'SALUTE')
    insist(drop['final']==salute['final']=='0' and drop['ruler']==salute['ruler']=='1'
           and float(drop['crown'])==0<float(salute['crown']) and
           rows.count('PASS Saved at the preview boundary without final victory')==1 and
           not any(tagged(rows,label) for label in ('REST','END','BALANCE')),'unexpected win or departure')
    return dict(case=case,session=log,seed=end.seed,game=end.game.hex(),region=end.region,boss=end.guardian,
                predictedPlan=expected[2],profile=profile,photos=shots,clues=clues,attacks=phases,
                timings=performance(rows,False,(1,)),halt=info)


def three_terrains(cases):
    auth=[]
    for source,copy in cases:
        current=first_images(source)
        cold=confirm(source,copy)
        first,again=cold['sessions']
        stamp=current['session']['session']
        other=again['session']
        insist(cold['source']==current['halt'] and first['sha256']==current['session']['sha256']
               and stamp['visit']!=other['visit'] and
               all(stamp.get(k)==other.get(k) for k in ('module','stage','players','windows')),
               'wrong cold launch')
        current['cold']=dict(case=copy,evidence=cold)
        auth.append(current)
    insist(len(auth)==3 and {c['region'] for c in auth}=={1,2,3} and
           len({c['game'] for c in auth})==len({c['seed'] for c in auth})==3,'missing terrain')
    bindings=[c['session']['session'] for c in auth]
    insist(len({(b['module'],b.get('windows')) for b in bindings})==1,'different game files')
    return dict(scope='Windows' if bindings[0].get('windows') else 'editor study',journeys=auth,
                writes=sum(c['halt']['writes'] for c in auth),photos=sum(len(c['photos']) for c in auth),
                receipts=len(auth),victories=0)


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('source')
    group=p.add_mutually_exclusive_group()
    group.add_argument('--images',action='store_true')
    group.add_argument('--terrains',nargs=5,metavar=('COLD1','SOURCE2','COLD2','SOURCE3','COLD3'))
    group.add_argument('--copy')
    group.add_argument('--check')
    group.add_argument('--next')
    group.add_argument('--crossed')
    a=p.parse_args()
    if a.terrains:
        names=[a.source,*a.terrains]
        result=three_terrains(list(zip(names[::2],names[1::2])))
    elif a.images:
        result=first_images(a.source)
    elif a.copy:
        result=clone(a.source,a.copy)
    elif a.check:
        result=confirm(a.source,a.check)
    elif a.next:
        result=prepare(a.source,a.next)
    elif a.crossed:
        result=crossed(a.source,a.crossed)
    else:
        result=boundary(a.source)[1]
    print(json.dumps(result,indent=2))
