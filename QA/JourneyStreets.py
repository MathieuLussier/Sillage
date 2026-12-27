"""Independent check of the two routes and reunion during a normal Windows run."""
import argparse
import json
import math
from ChapterSeeds import draw
from JourneyProof import CASES, fields, inspect, insist
from JourneyScenes import png


def routes(case):
    result = inspect(case, 2, 4, True, True, True)
    base = CASES / case
    launches = [json.loads(f.read_bytes()) for f in sorted(base.glob('Module-*.json'))]
    insist([v.get('streets') for v in launches] == [True, False], 'single two-route journey and Vault')
    stage = launches[0]['published']
    seed = launches[0]['seed']
    target = draw(seed, 2, stage)
    insist(target[0] == 2, 'wrong urban draw')
    sites = None
    samples = []
    for peer, owner in enumerate(result['people'], 1):
        insist(owner['pairs'][2] == target[:2] and owner['victory'] == 1 and
               owner['receiptsChecked'] == 4 and owner['seat'] == peer-1, 'same world with both owners')
        folder = base / 'Saved/BancEssai' / ('Peer%d' % peer)
        rows = (folder / 'run.log').read_text('utf-8-sig').splitlines()
        trial = [(i, fields(s)) for i,s in enumerate(rows) if s.startswith('STREETS ')]
        insist([v['step'] for _,v in trial] == ['1','2'], 'separate and meet once')
        times = []
        for (index,d),action in zip(trial, ('separate','together')):
            key = 'A2-'+action
            insist(rows[index+1].startswith('CAPTURE '+key+' ') and d['act']=='2' and d['region']=='2' and
                   int(d['seat'])==peer-1 and min(float(d['hpA']),float(d['hpB']))>0,
                   'both alive, recorded while playing act II')
            t, tick = map(int,d['t'].split(':'))
            times.append(60*t+tick)
            a, b = (float(d['ax']),float(d['ay'])), (float(d['bx']),float(d['by']))
            plan = [(float(d['x'+k]),float(d['y'+k])) for k in '123']
            insist(sites is None or sites==plan, 'city layout must match')
            sites = plan
            done = int(d['done'])
            gap = math.dist(a,b)
            if action == 'separate':
                insist(not (done & 6) and math.dist(plan[0],plan[1])>18 and
                       math.dist(a,plan[0])<9 and math.dist(b,plan[1])<9, 'two distinct approaches')
            else:
                insist((done & 6)==6 and not (int(d['started']) & 16) and gap<8 and
                       max(math.dist(p,plan[2]) for p in (a,b))<12, 'regroup at the common objective')
            samples.append(dict(peer=peer, action=action, clock=d['t'], metres=round(gap,3),
                                host=a, guest=b, sites=done, image=png(folder,key,(1024,576))))
        insist(times[0] < times[1], 'out of order')
    return dict(case=case, package=launches[0]['package'], seed=seed, plan=target, sites=sites, samples=samples)


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('case')
    print(json.dumps(routes(cli.parse_args().case), indent=2))
