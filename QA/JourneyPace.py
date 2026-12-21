"""Check direct, exploratory and full paths at the same seed and build.

These measurements describe an automatic player. They cannot predict the
time a person spends thinking. Simulation steps and wall time are separate.
"""
import argparse
import json
from JourneyBooks import journey
from JourneyCohort import identity
from JourneyControls import check
from JourneyDetours import examine
from JourneyProof import CASES, inspect, insist
from JourneySteps import archive, snapshots


def sample(case, route, stage, windows):
    base=(CASES/case).resolve()
    insist(base.name==case and base.parent==CASES.resolve(), 'isolated sample')
    person,=inspect(case,1,4,True,True,True)['people']
    game,cold=person['visits']
    insist(not game['resume'] and not game['openVault'] and game['noEdit'] and cold['openVault']
           and not cold['resume'] and cold['noEdit'] and person['victory']==1 and person['haltReads']==3
           and person['receiptsChecked']==4 and not person['paid'] and not person['changes'],'fresh unedited game')
    first,again=person['engine']['logs']
    stamp=identity(first,1,stage,windows)
    insist(identity(again,1,stage,windows)==stamp and first['session']['visit']!=again['session']['visit']
           and all(row['session']['explore']==route for row in (first,again)), 'different builds or routes')
    if route:
        detail=examine(case,True)
        insist(detail['actualTime'], 'accelerated journey')
    else:
        detail=archive(case,stage,True)
        insist(not detail['missing'], 'missing direct journey writes')
        journey(case,1,True)
    view,=check(case,1,True,True)['profiles']
    insist(view['module']==stamp['module'] and view['stage']==stage and view['peer']==1
           and view['changes']==0 and 'duration' in view, 'missing separate clocks')
    times=view['duration']
    labels=view['timings']
    trail=snapshots(base)
    end=trail[-1]
    insist(end.serial==len(trail) and not end.active and end.profile[1]==1 and end.cleared==4
           and end.act==4 and not any(end.worn) and len(end.copies)==16+8*route and len(end.held)==8*route,
           'incomplete deposits or final status')
    insist(all(book.kit==end.kit for book in trail),'unrequested change')
    for act,segment in enumerate(times['segments'],1):
        bank=next(b for b in trail if b.cleared==act)
        insist(segment['act']==act and segment['endStep']==60*bank.clock[0]+bank.clock[1]
               and bank.game==end.game and bank.active,'clock vs deposit')
        if act<4:
            entry=next(b for b in trail if b.act==act+1)
            insist(entry.progress==bank.progress and entry.journal==bank.journal and
                   entry.cooldowns==bank.cooldowns and entry.signature()==bank.signature(),'changed despite no edit')
    return dict(case=case,route=route,identity=stamp,proofs=[first,again],seed=int(person['seed']),
                campaign=end.game.hex(),draw=person['pairs'],hero=end.hero,quality=labels['bands'][0]['quality'],
                controls=view['controls'],duration=times,frames=labels,level=end.level,choices=end.earned,
                end=end.summary(),upgraded=person['upgraded'])


def compare(paths):
    insist([p['route'] for p in paths]==[0,1,2] and len({p['case'] for p in paths})==3,'one of each route')
    insist(len({p['campaign'] for p in paths})==3 and len({s['sha256'] for p in paths for s in p['proofs']})==6,
           'reused journey or process')
    first=paths[0]
    for key in ('identity','seed','draw','hero','quality','controls'):
        insist(all(p[key]==first[key] for p in paths), 'different comparison setting '+key)
    values=[]
    for p,target in zip(paths,((20,30),(30,40),(40,50)),strict=True):
        times=p['duration']
        real=times['realSeconds']
        values.append(dict(route=p['route'],targetMinutes=target,simulationMinutes=times['simulationSteps']/3600,
                           moveSeconds=times['moveSeconds'],combatSeconds=times['combatSeconds'],
                           menuSeconds=real['menus'],haltSeconds=real['rests'],processMinutes=real['total']/60,
                           twoLoadBands=p['frames']['bothBands'],items=p['end']['finds'],held=len(p['end']['reserve'])))
    return dict(scope='Windows' if first['identity']['package'] else 'editor study',measurements=values,sources=paths)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('cases',nargs=3,help='direct, exploration, full')
    scope=cli.add_mutually_exclusive_group(required=True)
    scope.add_argument('--editor',action='store_true')
    scope.add_argument('--windows',action='store_true')
    cli.add_argument('--stage',type=int,required=True,choices=range(4,13))
    a=cli.parse_args()
    result=compare([sample(name,n,a.stage,a.windows) for n,name in enumerate(a.cases)])
    print(json.dumps(result,indent=2))
