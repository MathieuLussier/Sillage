"""Cross-check a set of four real local journeys on a single game build.

A successful set covers four launches and the cold vault visits. It does
not cover interruptions, artistic decisions, remote play or release tests.
A private preview is never counted as a Windows package.
"""
import argparse
import json
import re
import struct
from JourneyProof import CASES, insist, inspect
from JourneyBooks import journey
from JourneyControls import check
from JourneySummary import measure


def identity(log, players, stage, windows):
    bound=log['session']
    package=bound.get('windows')
    insist(bool(package)==windows and bound['stage']==stage and bound['players']==players,
           'wrong delivery, scope or player count')
    insist(re.fullmatch('[A-F0-9]{64}',bound['module']) and
           (not windows or re.fullmatch('[A-F0-9]{64}',package)), 'incomplete build signature')
    return dict(module=bound['module'],stage=stage,package=package)


def continuity(state):
    level,xp,need,count=state
    return int(level),struct.pack('<ff',float(xp),float(need)).hex(),int(count)


def shared_boundaries(owners):
    # Compare confirmed steps. Who waited longer in the menus, where
    # they walked and which cards they picked remain individual.
    def limits(owner):
        return [(step['act'],step['clock'],*continuity((step['level'],step['xp'],step['need'],0))[:2])
                for step in owner['halts']]
    first=owners[0]
    moments=limits(first)
    visits=[entry['session'] for entry in first['proofs']]
    insist(all(limits(o)==moments and [e['session'] for e in o['proofs']]==visits for o in owners),
           'different confirmed halt step, shared XP or session')
    measured=[o['duration'] for o in owners if o['duration'] is not None]
    if not measured:
        return None
    ends=[s['endStep'] for s in measured[0]['segments']]
    insist(len(measured)==len(owners) and len(ends)==4 and all(
           [s['endStep'] for s in t['segments']]==ends and t['simulationSteps']==ends[-1]
           for t in measured),'differing confirmed steps per owner')
    for act,clock,*_ in moments:
        seconds,tick=map(int,clock.split(':'))
        insist(0<=tick<60 and seconds*60+tick==ends[act-1],'clock at shared departure')
    return ends


def sample(case, players, stage, windows, paid=True):
    root=(CASES/case).resolve()
    insist(root.parent==CASES.resolve() and root.name==case,'isolated journey only')
    proof=inspect(case,players,4,True,True,True)
    ledgers=journey(case,players,True)
    controls=check(case,players,True,True)
    team=measure(case,players,True) if players>1 else None
    owners=[]
    people=proof['people']
    signature=identity(people[0]['engine']['logs'][0],players,stage,windows)
    for index,(person,owner,view) in enumerate(zip(people,ledgers['owners'],controls['profiles'],strict=True),1):
        insist(view['peer']==index and view['seat']==owner['seat']==person['seat'],'changed owner')
        game,cold=person['visits']
        insist(not game['resume'] and not game['openVault'] and cold['openVault'] and not cold['resume']
               and bool(game['noEdit'])!=paid and person['victory']==1 and person['vault'] and person['fresh']
               and person['returns']==0 and person['haltReads']==3 and person['receiptsChecked']==4,
               'not a single fresh journey, or no cold launch')
        logs=person['engine']['logs']
        launch,restart=logs
        insist(all(identity(log,players,stage,windows)==signature for log in logs)
               and launch['session']['visit']!=restart['session']['visit'],'different builds or same process')
        insist(launch['session']['explore']==0 and view['module']==signature['module'] and
               view['stage']==stage,'mixed evidence')
        receipts=owner['original'][-1]
        insist(receipts['lots']==owner['fresh']['lots']==4 and
               receipts['finds']==owner['fresh']['finds']==len(person['parcels']) and
               len(set(owner['boss']))==4,'incomplete receipts')
        insist(len(owner['transactions'])==person['changes']==view['changes']==(3 if paid else 0)
               and all(row['changed'] for row in owner['transactions']),'missing effective edits')
        entries=person['entries']
        insist([a for a,_ in entries]==[1,2,3,4] and list(person['rests'])==[1,2,3] and
               list(person['clock'])==[1,2,3,4],'invalid itinerary')
        passages=[]
        for act in range(1,4):
            old=person['halts'][act]
            new=entries[act][1]
            insist(continuity(old)==continuity(new),'level, exact XP, threshold or personal choices')
            passages.append(dict(act=act,level=old[0],xp=old[1],need=old[2],choices=old[3],
                                 clock=person['boundaries'][act-1][1],rest=person['rests'][act],
                                 purchase=owner['transactions'][act-1] if paid else None))
        owners.append(dict(seat=owner['seat'],hero=owner['hero'],peer=index,proofs=logs,
             pages=view['controls'],images=view['pictures'],halts=passages,purse=owner['purse'],
             receipts=receipts,reopen=owner['fresh'],boss=owner['boss'],paid=owner['paid'],
             clock=person['clock'],upgraded=person['upgraded'],timings=view['timings'],
             choices=owner['choices'],casts=view.get('casts'),duration=view.get('duration')))
    insist(len(owners)==players,'missing profile')
    steps=shared_boundaries(owners)
    if windows:
        insist(steps is not None,'no confirmed four-act clock in this package')
    if paid and players==1:
        insist(owners[0]['upgraded'] and len(owners[0]['casts'])==4,'missing solo activation or later rank')
    if players>1:
        insist({p['pages']['language'] for p in owners}=={'fr','en'},'host and guest settings')
    return dict(case=case,players=players,paid=paid,identity=signature,campaign=ledgers['adventure'],
                seed=people[0]['seed'],draw=people[0]['pairs'],owners=owners,confirmedSteps=steps,
                duplicateHero=bool(team and team['duplicateHero']),relay=team['relay'] if team else None,
                spacing=controls['profiles'][0].get('spacing'),company=ledgers['company'])


def combine(runs):
    insist([r['players'] for r in runs]==[1,2,3,4] and len({r['case'] for r in runs})==4,
           'require one run per party size')
    first=runs[0]
    insist(all(r['identity']==first['identity'] and r['paid']==first['paid'] for r in runs),
           'different modules, packages or halt scenarios')
    insist(len({r['campaign'] for r in runs})==4,'reused campaign')
    people=[owner for sample in runs for owner in sample['owners']]
    insist(len(people)==10 and len({log['sha256'] for p in people for log in p['proofs']})==20,
           'a player or session was counted twice')
    spreads=[dict(players=r['players'],**sample) for r in runs[1:] for sample in r['spacing'].values()]
    repeat=any(r['duplicateHero'] for r in runs)
    relay=any(r['relay'] for r in runs)
    widest=max(spreads,key=lambda s:float(s['metres']))
    if first['identity']['package']:
        insist(repeat and relay and float(widest['metres'])>0,
               'missing same-class pair, simulated latency or separated players')
    return dict(scope='Windows' if first['identity']['package'] else 'editor study',
                build=first['identity'],runs=runs,journeys=4,owners=len(people),uniqueEndings=4,
                receipts=sum(p['receipts']['lots'] for p in people),
                pieces=sum(p['receipts']['finds'] for p in people),
                personalStops=sum(len(p['halts']) for p in people),
                purchases=sum(step['purchase'] is not None for p in people for step in p['halts']),
                sharedClass=repeat,delay=relay,widest=widest,
                bothBands=[r['players'] for r in runs if all(o['timings']['bothBands'] for o in r['owners'])])


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('cases',nargs=4,help='solo, duo, trio, four in that order')
    scope=cli.add_mutually_exclusive_group(required=True)
    scope.add_argument('--windows',action='store_true')
    scope.add_argument('--editor',action='store_true')
    cli.add_argument('--stage',type=int,required=True,choices=range(4,13))
    cli.add_argument('--keep',action='store_true',help='unchanged equipment run')
    a=cli.parse_args()
    runs=[sample(case,n,a.stage,a.windows,not a.keep) for n,case in enumerate(a.cases,1)]
    print(json.dumps(combine(runs),indent=2))
