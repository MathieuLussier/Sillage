"""Record legal, portable controls for a rendered Act I replay.

Only walking direction and choices are sent. UE regenerates enemy targets
and buttons with the shared autopilot. The same isolated seed must produce
the same hands, results, kills, casts, techniques and dodge ticks.
"""
import argparse
import csv
import re
import subprocess
from pathlib import Path


def select(log):
    rows, options = {}, {}
    for line in log.read_text(encoding='utf-8-sig').splitlines():
        data = line.split()
        if not data or data[0] not in ('RUN','PICKS','DELTA') or data[1]=='hero':
            continue
        h, style, seed = map(int,data[1:4])
        key = 6*h+style,seed
        rows.setdefault(key,{})[data[0]]=line
    for (index,seed),records in rows.items():
        if 'DELTA' not in records:
            continue
        core,one,two = [int(n) for n in records['DELTA'].split()[4::2]]
        run=list(map(int,records['RUN'].split()[4:]))
        level,seconds,_,_,_,won,_,_,active,kills,_,shots=run[:12]
        casts,skills,dashes,relay=map(int,records['PICKS'].split()[4:8])
        if not (won and core and (one or two) and active>0 and shots and kills):
            continue
        # Select a measured example. Never use this filtered sample to
        # estimate odds, balance or the number of useful hands.
        assert (index%6==5)==(sum(run[13:16])==0)
        rating=(bool(one),bool(casts and skills and dashes),int(relay==3),
                min(active,180),min(kills,150),-level,-seconds,-seed)
        if index not in options or options[index][0]<rating:
            options[index]=(rating,seed,records,core,one or two)
    return options


def offers(stream, receipts, expected):
    """Read the simulation receipt alongside the inputs. No labels enter UE."""
    count = 1
    ranks, issued, chosen = {}, set(), []
    hands = [line.split() for line in stream if line.startswith('H ')]
    info = []
    for hand, receipt in zip(hands, receipts, strict=True):
        _, tick, *fields = hand
        tag, at, milestone, reward, kind, *levels = receipt.split()
        milestone, reward = int(milestone), int(reward)
        if tag != 'F' or at != tick or len(levels) != 3 or reward not in range(4):
            raise ValueError(f'Bad receipt {receipt}')
        if not reward:
            count += 1
        elif reward in issued:
            raise ValueError('Repeated optional reward')
        else:
            issued.add(reward)
        defining = {3:'passive', 5:'calling', 7:'passive', 9:'path'}.get(count) if not reward else None
        if milestone != count or kind not in ((defining,) if defining else ('oath', 'card')):
            raise ValueError(f'Unexpected milestone {count} at {receipt}')
        low, high = {'card':(0,74), 'passive':(1,13), 'calling':(0,4), 'path':(0,4), 'oath':(0,10)}[kind]
        a, b, c, keep, x, y, z, pick = map(int, fields)
        before, after=(a,b,c),(x,y,z)
        if (not all(low <= n < high for n in (a,b,c,x,y,z)) or len({a,b,c}) != 3 or
                (keep==-1 and before!=after) or (0<=keep<3 and before[keep]!=after[keep]) or
                len({x,y,z}) != 3 or keep not in range(-1,3) or pick not in range(3) or
                (kind != 'card' and keep >= 0)):
            raise ValueError(f'Invalid choices at {receipt}')
        levels = list(map(int, levels))
        if kind == 'card':
            if (levels != [ranks.get(i,0)+1 for i in (x,y,z)] or
                    any(level > (3 if card<72 else 1) for level,card in zip(levels,(x,y,z)))):
                raise ValueError(f'Rank mismatch at {receipt}')
            selected = (x,y,z)[pick]
            ranks[selected] = levels[pick]
            chosen.append(selected)
        elif levels != [1,1,1]:
            raise ValueError(f'Ranked {kind}')
        info.append((milestone, reward, kind, levels))
    picks, = [line.split() for line in expected if line.startswith('PICKS ')]
    if chosen != list(map(int,picks[9:])):
        raise ValueError('Ordinary rewards do not match the simulation')
    return info

def record(source,folder,binary,indices):
    options=select(source)
    if not set(indices)<=set(options):
        raise ValueError(f'Missing examples {sorted(set(indices)-set(options))}')
    for index in indices:
        _,seed,records,point1,point2=options[index]
        output=subprocess.run([str(binary.resolve()),f'{index}:tape:{seed}'],
            check=True,encoding='utf8',stdout=subprocess.PIPE).stdout.splitlines()
        for text in records.values():
            if text not in output:
                raise ValueError(f'Run {index} did not reproduce {text}')
        stream=[f'S {index//6} {seed} {int(index%6==5)} {point1} {point2}']
        stream.extend(line for line in output if line.startswith(('H ','M ')))
        end,=[line for line in output if line.startswith('END ')]
        receipts=[line for line in output if line.startswith('F ')]
        offers(stream,receipts,records.values())
        dest=folder/f'{index:02d}'
        dest.mkdir(parents=True,exist_ok=False)
        (dest/'Input.tsv').write_text('\n'.join(stream)+'\n',encoding='ascii')
        (dest/'Expected.txt').write_text('\n'.join([end,*records.values()])+'\n',encoding='ascii')
        (dest/'Offers.tsv').write_text('\n'.join(receipts)+'\n',encoding='ascii')
        print(index,seed,point1,point2,end)


def check_tableau(live, run, source, stats, count, hero):
    """The last three captures are the arrival, the close shot and the score."""
    views = re.findall(r'^CAPTURE (arrival|victory|results) page=\d+ frame=(\d+) ',run,re.M)
    if ([v[0] for v in views] != ['arrival','victory','results'] or
            [int(v[1])-int(views[0][1]) for v in views] != [0,73,175] or
            not re.search(fr'^TABLEAU hero={hero} scale=1\.270\s*$',run,re.M)):
        raise ValueError(f'Incomplete victory in {live}')
    families = (source/'Offers.tsv').read_text(encoding='ascii').splitlines()
    actual = [line.replace('OFFER ', 'F ', 1) for line in run.splitlines() if line.startswith('OFFER ')]
    if families != actual:
        raise ValueError(f'Offer type or rank mismatch in {live}')
    timing = re.search(r'^CONTACT weapon=(\d+) power=(\d+) skill=(\d+) dodge=(\d+) overlap=(\d+) '
                       r'final=(\d+) hidden=(\d+) starts=(\d+)\s*$', run, re.M)
    if not timing:
        raise ValueError(f'Missing timing comparison in {live}')
    attacks, casts, skills, dashes, overlaps, final, hidden, starts = map(int, timing.groups())
    _, _, wanted_casts, wanted_skills, dash_frames, _, _ = map(int, stats.split())
    checked = attacks+casts+skills+dashes
    if (not attacks or attacks > count or casts > wanted_casts or skills > wanted_skills or dashes > starts or
            checked+final+hidden != count+wanted_casts+wanted_skills+starts or
            not starts <= dash_frames <= starts*12 or overlaps*2 > checked):
        raise ValueError(f'Bad timing totals in {live}')
    covered = re.findall(r'^COVERED weapon=(\d+) power=(\d+) skill=(\d+) dodge=(\d+)\s*$',run,re.M)
    if len(covered)!=1 or any(int(value)>starts for value,starts in
                              zip(covered[0],(attacks,casts,skills,dashes),strict=True)):
        raise ValueError(f'Bad layer counts in {live}')
    return tuple(map(int,timing.groups()+covered[0]))

def check(index,folder,tableau=False):
    source=folder/f'{index:02d}'
    live=source/'Saved'/'BancEssai'/'InputProof'
    expected=(source/'Expected.txt').read_text(encoding='ascii').splitlines()
    script=(source/'Input.tsv').read_text(encoding='ascii').splitlines()
    if (source/'Offers.tsv').exists():
        offers(script,(source/'Offers.tsv').read_text(encoding='ascii').splitlines(),expected)
    _,hero,seed,auto,a,b=script[0].split()
    if int(hero)!=index//6 or int(auto)!=int(index%6==5) or (source/'Input.tsv').read_bytes()!=(live/'Input.tsv').read_bytes():
        raise ValueError(f'Wrong class or input stream for {index}')
    picks=[line.split() for line in script if line.startswith('H ')]
    run=(live/'run.log').read_text(encoding='utf-8-sig')
    stats=expected[0][4:]
    if ('FAIL ' in run or 'PASS Full input replay' not in run or
            f'DRIVE hero={hero} seed={seed} automatic={auto} hands={len(picks)}' not in run or
            not re.search(r'^DONE .*failed=0\s*$',run,re.M)):
        raise ValueError(f'Run {index} failed. See {live/"run.log"}')
    result=re.search(r'^ARRIVAL (.+?) hands=(\d+) fire=(\d+) drawn=(\d+) missed=0\s*$',run,re.M)
    if not result or result[1]!=stats or int(result[2])!=len(picks):
        raise ValueError(f'Run {index} expected {stats} and {len(picks)} hands, got {result}')
    images=['opening','results','point-a']
    if tableau or 'TABLEAU ' in run or 'CONTACT ' in run:
        check_tableau(live,run,source,stats,int(result[3]),hero)
        images.extend(('arrival','victory'))
    if a!=b:
        images.append('point-b')
    for i,(_,at,_,_,_,keep,x,y,z,slot) in enumerate(picks):
        if f'SELECT step={at} ids={x}/{y}/{z} keep={keep} slot={slot}' not in run:
            raise ValueError(f'Run {index} hand {i}')
        images.append(f'hand-{i:02d}')
    for image in images:
        file=live/(image+'.png')
        if file.stat().st_size<8000:
            raise ValueError(str(file))
    return [index,hero,str(index%6),seed,*stats.split(),result[2],result[3],result[4],len(images)]


def receipt(index,folder,row):
    source=folder/f'{index:02d}'
    live=source/'Saved'/'BancEssai'/'InputProof'
    run=(live/'run.log').read_text(encoding='utf-8-sig')
    stats=(source/'Expected.txt').read_text(encoding='ascii').splitlines()[0][4:]
    return [*row[:4],*check_tableau(live,run,source,stats,int(row[12]),int(row[1]))]


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('folder',type=Path)
    cli.add_argument('--record',type=Path)
    cli.add_argument('--binary',type=Path,default=Path('Local/CheckOmegaRuns/OmegaRuns.exe'))
    cli.add_argument('--indices',type=int,nargs='+',choices=range(54),default=list(range(54)))
    cli.add_argument('--report',type=Path)
    cli.add_argument('--contacts',type=Path,help='Save sampled and fully overwritten layers at the start of each action')
    cli.add_argument('--tableau',action='store_true',help='Require timing checks, offer receipts and three end-of-act screens')
    args=cli.parse_args()
    if args.record:
        record(args.record,args.folder,args.binary,args.indices)
    else:
        rows=[check(i,args.folder,args.tableau) for i in args.indices]
        if args.contacts:
            receipts=[receipt(i,args.folder,row) for i,row in zip(args.indices,rows,strict=True)]
            with args.contacts.open('w',encoding='utf8',newline='') as out:
                writer=csv.writer(out,delimiter='\t',lineterminator='\n')
                writer.writerow('Essai Héros Ligne Graine Attaques Pouvoirs Techniques Esquives Simultanés Fin HorsChamp DépartsEsquive ArmeCouverte PouvoirCouvert TechniqueCouverte EsquiveCouverte'.split())
                writer.writerows(receipts)
        if args.report:
            with args.report.open('w',encoding='utf8',newline='') as out:
                writer=csv.writer(out,delimiter='\t',lineterminator='\n')
                writer.writerow('Essai Héros Ligne Graine Pas Victimes Pouvoirs Techniques PasEsquive Niveau Victoire Mains Attaques Présences Images'.split())
                writer.writerows(rows)
        print(f'{len(rows)} runs matched, {sum(int(x[4]) for x in rows)} ticks, {sum(int(x[11]) for x in rows)} decisions, {sum(x[-1] for x in rows)} captures')
