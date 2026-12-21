"""One paid solo halt and a second paid halt as host on the same account.

The seed, hero, seat, chapter and item model deliberately coincide. Only
the adventure and copy identifiers distinguish the two transactions. Use
isolated duplicates of a normal A01 journey and keep both originals.
"""
import argparse
import hashlib
import json
import os
import re
import struct
from JourneyBoundary import boundary, isolated
from JourneyBooks import Book, EXTENT, LOT_SIZE, direct_drop, draw, owner_state, traits
from JourneyControls import casts_for, performance
from JourneyForge import replay
from JourneyProof import CASES, account, engine_rows, fields, inspect, insist
from JourneyRecovery import SIDECARS
from JourneyReturn import checkpoint
from JourneySteps import equipment, prefix, run_state, snapshots, vital_transition


class Shared(Book):
    def lot_key(self, identity, act, seat):
        return identity, act, seat


def home(case, solo=False):
    name=r'A01-DeuxParties[0-9]+[a-zA-Z]?' + (r'Solo[a-zA-Z0-9]*' if solo else '')
    base=(CASES/case).resolve()
    insist(re.fullmatch(name,case) and base.parent==CASES.resolve() and base.name==case,
           'reserved isolated case')
    return base


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def pair(folder):
    records=[]
    for letter in 'AB':
        path=folder/(letter+'.sav')
        insist(path==path.resolve() and path.is_relative_to(CASES.resolve()),'unexpected ledger')
        raw=path.read_bytes()
        parsed=Shared(raw,letter,'Editor11')
        parsed.raw=raw
        records.append(parsed)
    a,b=sorted(records,key=lambda x:x.serial)
    insist(a.serial+1==b.serial,'nonconsecutive slots')
    return a,b


def files(folder,group):
    allowed=('A.sav','B.sav',*SIDECARS)+(('Peer.txt','Company.sav') if group else ())
    out={}
    for leaf in allowed:
        path=folder/leaf
        if not path.exists():
            continue
        insist(path.resolve()==path and path.is_file() and path.is_relative_to(CASES.resolve()),'unexpected input')
        out[leaf]=sha(path.read_bytes())
    insist({'A.sav','B.sav'}<=out.keys() and ('Company.sav' in out)==group,'incomplete input')
    return out


def copy(source,folder,record,manifest):
    insist(os.environ.get('SILLAGE_QA_LOCAL')=='1' and not folder.exists() and
           folder.resolve()==folder and folder.is_relative_to(CASES.resolve()) and
           record.resolve()==record and not record.exists(),'fresh isolated destination only')
    folder.mkdir(parents=True,exist_ok=False)
    for name,digest in manifest['files'].items():
        data=(source/name).read_bytes()
        with (folder/name).open('xb') as stream:
            stream.write(data)
        insist(sha((folder/name).read_bytes())==digest,'copy differs')
    with record.open('x',encoding='utf8') as stream:
        json.dump(manifest,stream,indent=2)
    return manifest


def seed_host(case,source,module,package):
    base=home(case)
    folder=base/'Saved/BancEssai'
    insist(folder.is_dir() and not list(folder.iterdir()) and not list(base.glob('Module-*')),
           'new duo only')
    solo,info=boundary(source)
    ref=info['session']
    insist(solo.hero==3 and solo.seed==917 and ref['module']==module and
           ref.get('windows','')==package and solo.revision==6 and solo.hero_talents==2 and
           info['copy']==4 and solo.active and solo.profile==(20,0,0,0),'first paid halt of this build')
    root=isolated(source)/'Saved/BancEssai'
    initial=dict(case=case,source=source,module=module,package=package,files=files(root,False),
                 serial=solo.serial,original=solo.digest,solo=solo.game.hex())
    return copy(root,folder/'Peer1',base/'Solo.json',initial)


def suspended(book,original):
    # Include the inactive slot, the old solo watermark and the mode.
    # The permanent account is shared and may legitimately have changed.
    end=EXTENT['Editor11']
    for lo,hi in ((588,62308),(67400,67404),(67408,129136),(end,end+LOT_SIZE)):
        insist(book.raw[lo:hi]==original.raw[lo:hi],'changed suspended data at '+str(lo))
    for number,item in original.inventory.items():
        insist(book.inventory.get(number)==item,'solo item changed')


def trace(base,peer=0):
    folder=base/'Saved/BancEssai'
    if peer:
        folder=folder/('Peer%d'%peer)
    return engine_rows(base,peer or 1,(folder/'run.log').read_text('utf-8-sig').splitlines())


def check_owner(folder,group,seat,prior,person,rows):
    old,book=pair(folder)
    ident=group[8:24]
    key=(ident,1,seat)
    first=4 if prior else 0
    hero=(3,8)[seat]
    goods,choices,purse=owner_state(group,seat,917,ident,settled=1)
    kills,=struct.unpack_from('<i',group,256+32)
    actor=256+(seat+1)*61716
    insist(struct.unpack_from('<i',group,actor+8)[0]==hero,'hero')
    offer,=(fields(row) for row in rows if row.startswith('OUTFIT '))
    entry,=(fields(row) for row in rows if row.startswith('ENTRY '))
    stop,=(fields(row) for row in rows if row.startswith('STOP '))
    paid=person['paid'][1]
    cost=int(paid['cost'])
    number=int(paid['serial'])
    start=prior.profile[0] if prior else 0
    budget=start+purse[0]
    insist(int(entry['tree'])==(2 if prior else 0) and len(choices)==int(stop['choices'])
           and budget==int(paid['before'])==int(stop['balance']) and int(stop['shards'])==purse[0]
           and int(paid['after'])==budget-cost and book.profile==(budget-cost,0,kills,1),
           'wrong original tree, gains or debit')
    insist(int(offer['site'])==4 and int(offer['serial'])==int(stop['copy'])==number==first+4
           and int(offer['price'])==cost==120 and int(offer['op'])==1,'boss transaction')
    insist(book.mastery[hero]==sum(book.mastery)==kills+(prior.mastery[hero] if prior else 0),
           'unexpected mastery')
    insist(book.lots.get(key)==(ident,seat,purse[0],kills,3) and len(book.lots)==1+bool(prior)
           and not book.held and set(book.inventory)==set(range(1,number+1))
           and len(book.copies)==number and book.revision==(prior.revision if prior else 0)+6,
           'durable receipt, inventory or revision')
    parcels=[]
    for site in range(1,5):
        item=book.copies[key,site]
        insist(item.kind==goods[1,site]==direct_drop(917,1,seat,site)
               and item.serial==first+site and item.lines==traits(item.piece,item.model,917,1,seat,site,item.serial),
               'item identity')
        expected=replay(item,book.revision-1,cost) if site==4 else item
        insist(book.inventory[item.serial]==expected,'wrong modified copy')
        parcels.append((1,site,item.serial,item.model))
    insist(person['parcels']==parcels,'screen vs disk')
    kit=book.outfits[key]
    equipment(book,kit)
    insist(kit[0]==book.trees[hero]==(4 if prior else 2) and kit[3]==book.active_copies[hero] and number in kit[3],
           'new preparation')
    if prior:
        for b in old,book:
            suspended(b,prior)
        solo=(prior.game,1,0)
        insist(book.active and book.outfits[solo]==prior.outfits[solo] and book.outfits[solo]!=kit and
               book.copies[solo,4].kind==book.copies[key,4].kind and book.copies[solo,4].serial!=number,
               'distinct first-act receipts')
        equipment(book,prior.outfits[solo])
    return dict(ready=stop,summary=book.summary(),serial=number,tree=kit[0],debit=cost,earned=purse[0])

def duo(case):
    base=home(case)
    data=json.loads((base/'Solo.json').read_text('utf8'))
    solo=isolated(data['source'])/'Saved/BancEssai'
    _,initial=pair(solo)
    origin,info=boundary(data['source'])
    insist(data['case']==case and data['files']==files(solo,False) and
           initial.digest==origin.digest==data['original'] and data['solo']==origin.game.hex() and
           origin.serial==data['serial'] and data['module']==info['session']['module'] and
           data['package']==info['session'].get('windows',''),'initial files changed')
    proof=inspect(case,2,1,False,True,True)
    folder=base/'Saved/BancEssai'
    company=folder/'Peer1/Company.sav'
    group=company.read_bytes()
    insist(group[8:24]!=origin.game,'adventure identity reused')
    results=[]
    for seat,person in enumerate(proof['people']):
        rows,report=trace(base,seat+1)
        source,=report['logs']
        run=source['session']
        visit,=person['visits']
        insist(run['stage']==1 and run['players']==2 and run['module']==data['module'] and
               run.get('windows','')==data['package'] and not visit['resume'] and not visit['fast'] and
               person['seat']==seat and int(person['seed'])==917 and person['changes']==1 and
               person['haltReads']==1 and not person['victory'] and not person['rests'],'fresh paid host and guest')
        results.append(check_owner(folder/('Peer%d'%(seat+1)),group,seat,initial if not seat else None,person,rows))
        results[-1]['log']=source
        results[-1]['timings']=performance(rows,False,(1,))
    saved=checkpoint(company,fixture=dict(stage=1,people=results))
    return dict(case=case,solo=data,host=results[0],guest=results[1],party=saved,
                suspended=sha(initial.raw[588:62304]),soloCopy=info['copy'],soloTree=origin.hero_talents)


def prepare(case,target):
    before=duo(case)
    insist(not before['solo']['package'],'editor upgrade only')
    base=home(target,True)
    insist(not base.exists(),'new solo return only')
    source=home(case)/'Saved/BancEssai/Peer1'
    manifest=dict(source=case,target=target,files=files(source,True),host=before['host']['summary']['sha256'],
                  module=before['solo']['module'],seed=917)
    return copy(source,base/'Saved/BancEssai',base/'Overlap.json',manifest)


def manifest(target):
    base=home(target,True)
    data=json.loads((base/'Overlap.json').read_text('utf8'))
    origin=home(data['source'])/'Saved/BancEssai/Peer1'
    _,book=pair(origin)
    insist(data['target']==target and data['seed']==book.seed==917 and files(origin,True)==data['files']
           and book.digest==data['host'] and book.active and book.act==book.cleared==1 and len(book.lots)==2,
           'invalid shared-account fixture')
    return data,book


def initial(target):
    base=home(target,True)
    data,book=manifest(target)
    origin=duo(data['source'])
    folder=base/'Saved/BancEssai'
    build=json.loads((base/'Etapes/Build.json').read_text('utf-8-sig'))
    insist(build['seed']==917 and build['editor'] and build['stage']==build['published']==2 and
           data['module']==build['hash']==origin['solo']['module'] and files(folder,True)==data['files'] and
           set(data['files'])=={p.name for p in folder.iterdir()},'second stage module or inputs')
    return book.serial


def after(target):
    root=home(target,True)
    data,prior=manifest(target)
    reference=duo(data['source'])
    live=root/'Saved/BancEssai'
    insist(sha((live/'Company.sav').read_bytes())==data['files']['Company.sav'] and
           data['module']==reference['solo']['module'],'host checkpoint or module changed')
    solo=isolated(reference['solo']['source'])
    before,_=trace(solo)
    rows,logs=trace(root)
    current,=logs['logs']
    bound=current['session']
    insist(bound['stage']==2 and bound['players']==1 and bound['module']==data['module'] and
           not bound.get('windows'),'same editor required')
    result=account(before+rows,2,False,True)
    insist(result['returns']==1 and result['visits'][-1]['noEdit'] and list(result['paid'])==[1]
           and list(result['rests'])==[1] and result['haltReads']==3 and len(result['parcels'])==8 and
           not result['victory'],'one solo resume, no new payment and one departure')
    records=snapshots(root,Shared)
    prefix(prior,records[0])
    old,last=pair(live)
    insist([b.serial for b in records]==list(range(prior.serial+1,last.serial+1))
           and [old.digest,last.digest]==[b.digest for b in records[-2:]],'incomplete observations')
    original=(prior.game,1,0)
    party=(bytes.fromhex(reference['party']['session']),1,0)
    next_key=(prior.game,2,0)
    entry=next(b for b in records if b.act==2)
    for book in records:
        insist((book.region,book.guardian)==draw(917,book.act,2)[:2] and book.active and
               book.hero_talents==prior.hero_talents==4 and book.active_copies==prior.active_copies and
               all(book.inventory.get(k)==v for k,v in prior.inventory.items()),'account overwritten by solo')
        for key in original,party:
            insist(prior.lots[key]==book.lots[key] and prior.outfits[key]==book.outfits[key],
                   'changed paid preparation')
        equipment(book,book.kit)
        if book.act==2:
            insist(book.kit==prior.outfits[original] and book.kit!=prior.outfits[party] and
                   4 in book.worn and 8 not in book.worn and book.talents==2,'applied the other adventure')
        if book.serial<=entry.serial:
            insist(book.credited==prior.credited and book.signature()==prior.signature() and
                   book.progress[:4]==prior.progress[:4] and book.cooldowns==prior.cooldowns and
                   book.journal==prior.journal and book.profile==prior.profile and book.mastery==prior.mastery,
                   'free gain or altered progress')
    vital_transition(prior,entry)
    casts=casts_for(rows,records,(2,))
    insist(len(casts)==1 and last.cleared==last.act==2 and set(last.lots)=={original,party,next_key} and
           last.lots[next_key][-1]==0 and not last.held and len(last.copies)==len(last.inventory)==12 and
           last.profile[0]==prior.profile[0]+last.purse[1]-last.purse[0] and last.profile[1:]==prior.profile[1:],
           'wrong final credit')
    for site in range(1,5):
        item=last.copies[next_key,site]
        insist(item.serial==8+site and item.kind==direct_drop(917,2,0,site) and
               item.lines==traits(item.piece,item.model,917,2,0,site,item.serial) and
               last.inventory[item.serial]==item,'second solo lot')
    return dict(case=target,duo=reference,log=current,writes=len(records),original=run_state(prior),
                entry=run_state(entry),active=casts[0],last=run_state(last),receipts=last.summary(),
                preservedParty=data['files']['Company.sav'])


def same_departure(before,after):
    # The account can grow in the meantime. The suspended run and what
    # the player actually takes into the next region must not change.
    names=('game','seed','hero','act','cleared','region','guardian','progress','kit','journal',
           'casts','kills','bosses','power_ticks','cooldowns','battle','perks','passives','sigils',
           'charm','reward','hand','purse','credited','spoils')
    for name in names:
        insist(getattr(before,name)==getattr(after,name),'different solo state on entry: '+name)
    insist(before.hero_talents==before.talents==after.talents==2 and after.hero_talents==4
           and before.active_copies!=after.active_copies,'no conflicting account preparation')
    return names


def compare(target,control):
    from JourneyBoundary import crossed
    returned=after(target)
    branch=returned['duo']
    vanilla=crossed(branch['solo']['source'],control)
    a=snapshots(isolated(control))
    b=snapshots(home(target,True),Shared)
    common=same_departure(next(r for r in a if r.act==2),next(r for r in b if r.act==2))
    plain,shared=a[-1],b[-1]
    delta=branch['host']['earned']-branch['host']['debit']
    insist(plain.game==shared.game and plain.seed==shared.seed and plain.kit==shared.kit and
           (plain.guardian,plain.region)==(shared.guardian,shared.region) and
           plain.lots[1]==shared.lots[plain.game,1,0] and plain.purse[0]==shared.purse[0],
           'the two solo visits do not share the same origin')
    # New serials (and the rolls derived from them) are expected. Match
    # item types and owners, then reconcile each purse on its own route.
    awards=[]
    for site in range(1,5):
        x=plain.copies[2,site]
        y=shared.copies[(plain.game,2,0),site]
        insist(x.kind==y.kind and x.serial==site+4 and y.serial==x.serial+4,'redirected solo drop')
        awards.append(dict(site=site,kind=x.kind,direct=x.serial,shared=y.serial))
    insist(shared.profile[0]-plain.profile[0]==delta+shared.purse[1]-plain.purse[1],
           'net earnings from duo not kept exactly once')
    return dict(source=branch['solo']['source'],module=branch['solo']['module'],control=control,
                case=target,comparedOnEntry=common,entry=returned['entry'],direct=vanilla['first'],
                normalHalt=vanilla['halt'],sharedHalt=returned['last'],secondAwards=awards,
                netGroup=delta,directGain=plain.purse[1]-plain.purse[0],
                sharedGain=shared.purse[1]-shared.purse[0],
                commonChoices=plain.journal==shared.journal,commonTime=plain.clock==shared.clock,
                commonProgress=plain.progress==shared.progress)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('case')
    modes=cli.add_mutually_exclusive_group(required=True)
    modes.add_argument('--host',help='original paid solo case')
    modes.add_argument('--duo',action='store_true')
    modes.add_argument('--prepare',help='new destination for a return to solo')
    modes.add_argument('--return-solo',action='store_true')
    modes.add_argument('--compare',help='same solo continued without the hosted game')
    cli.add_argument('--module')
    cli.add_argument('--windows',default='')
    a=cli.parse_args()
    if a.host:
        result=seed_host(a.case,a.host,a.module,a.windows)
    elif a.duo:
        result=duo(a.case)
    elif a.prepare:
        result=prepare(a.case,a.prepare)
    elif a.compare:
        result=compare(a.case,a.compare)
    else:
        result=after(a.case)
    print(json.dumps(result,indent=2))
