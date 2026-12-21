"""Verify real process traces from Journey.ps1, including fragmented runs.
Each process writes %.9g for float XP. Compare the exact float32 bytes, not
the UI rounding. The proof may describe an editor study or a partial run.
It never infers the revision, gameplay content or a human review.
"""
import argparse,hashlib,json,re,struct,sys
from functools import lru_cache
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
CASES=ROOT/'Local/Phase6/Journey'
def insist(test,message):
    if not test:raise ValueError(message)
def fields(line):
    return dict(re.findall(r'\b(\w+)=([^\s]+)',line))
def integer(d,k):
    return int(d[k])
def progression(d):
    n=int(d['level'])
    q=int(d['choices'])
    f=float(d['xp'])
    cap=float(d['need'])
    insist(n>=1 and q>=0 and 0<=f<cap,'XP outstanding or malformed')
    return n,struct.pack('<f',f).hex(),struct.pack('<f',cap).hex(),q
def state(d):
    return [int(d['level']),d['xp'],d['need'],int(d['choices'])]
def account(rows,limit,request_vault=False,strict=False):
    trace=[];reopened=0;motions={};acts={};halts={};fees=set();receipts={};serials={};clock={}
    roster=None;seed=None;first=None
    checked=0;readback=False;receipt_batch=set();starts=0;normal=0;boundaries=[]
    maps=0;stop_visits=0;stopped=set();trees={};finish=0;finish_restored=False;confirmation=0;previous=None
    offered=set();begun=False;prior=0;updated=False;armory=tree=clear=False
    history={};active=0;sealed=False;changes=0;ordered=[]
    outfits={};paid={};fresh=False;vault_open=False
    for no,row in enumerate(rows,1):
        key=row.partition(' ')[0];d=fields(row)
        def check(good,label):
            insist(good,'line %d · %s'%(no,label))
        if key=='JOURNEY':
            check(not begun,'missing end of process')
            check(d['normalRules']=='1' and (not strict or d['fast']=='0'),'qualification')
            check(seed in (None,d['seed']),'changed seed')
            seed=d['seed'];begun=True;previous=None;sealed=False;stop_visits=0;stopped=set()
            check(not receipt_batch and not readback,'unfinished receipt verification')
            trace.append({x:int(d[x]) for x in ('peer','resume','fast','noEdit','openVault')})
            if d['openVault']=='1':check(finish==1,'vault before victory')
            elif trace[-1]['resume']:reopened+=1
            else:check(not acts,'second fresh adventure')
        elif key=='CAPTURE' and row.startswith('CAPTURE A0-start '):
            check(begun and not trace[-1]['openVault'],'unexpected start screen')
            if not trace[-1]['resume']:starts+=1
        elif key=='FAIL' or key=='INTERRUPTED':check(False,'reported failure')
        elif key=='ENTRY':
            check(begun and seed==d['seed'] and not trace[-1]['openVault'],'opening')
            n=int(d['act'])
            maps+=1;check(normal==maps,'draw not confirmed by process')
            seat=int(d['seat'])
            check(roster in (None,seat),'seat changed');roster=seat
            if first is None:
                check(n==1 and progression(d)[0]==1 and float(d['xp'])==0 and int(d['choices'])==0,'fresh start')
                first=n
            if n in acts:
                check(trace[-1]['resume'] and previous is None and n==len(acts) and n in halts,'unsolicited return')
                check(progression(halts[n])==progression(d) and d['t']==halts[n]['t'],'changed state at recovered halt')
            elif n>1:
                check(previous==n-1 and n-1 in halts,'skipped halt')
                check(progression(halts[n-1])==progression(d),'progression changed at crossing')
                check(halts[n-1]['t']==d['t'],'simulation clock advanced during preparation')
                check(n-1 in motions,'unmeasured departure')
                check(n-1 in fees or trace[-1]['resume'] or trees[n-1]==d['tree'],'unexpected talent change')
                check(prior==2,'missing memory checks')
                check((n-1 in fees) or trace[-1]['noEdit'],'missing edit')
                prior=0
            pair=(int(d['region']),int(d['guardian']))
            check(1<=min(pair)<=max(pair)<=3 and acts.get(n,pair)==pair,'changed draw')
            acts[n]=pair;previous=n;active=n;ordered.append((n,state(d)));trees[n]=d['tree']
            if n>1:boundaries.append((n,d['t']))
        elif key=='OFFER':
            token=(int(d['act']),d['token'])
            check(token not in offered,'offer replayed')
            offered.add(token)
        elif key=='STOP':
            n=int(d['act'])
            check(n==active and n in (1,2,3) and n in acts and n not in stopped,'invalid halt')
            check(readback and not receipt_batch,'halt without current durable receipt')
            stop_visits+=1;stopped.add(n);readback=False
            check((n,4) in receipts and receipts[(n,4)][0]==int(d['copy']),'boss copy not found')
            if n in halts:
                check(trace[-1]['resume'] and progression(halts[n])==progression(d),'reloaded halt')
                check(all(halts[n][k]==d[k] for k in ('t','copy','shards')),'replayed reward')
            halts[n]=d;confirmation+=1
            armory=tree=clear=False
        elif key=='PARCEL':
            check(begun and roster==int(d['owner']),'foreign receipt')
            n=int(d['act']);site=int(d['site']);copy=int(d['serial']);item=int(d['model'])
            check(0<n<=active and 1<=site<=8 and copy>0,'parcel')
            origin=n,site
            check(receipts.get(origin,(copy,item))==(copy,item),'changed copy on receipt')
            check(serials.get(copy,origin)==origin,'serial reused across two sites')
            check(origin not in receipt_batch,'parcel repeated in same deposit')
            receipt_batch.add(origin)
            receipts[origin]=(copy,item);serials[copy]=origin
        elif key=='OUTFIT':
            n=int(d['act']);s=int(d['site']);ident=int(d['serial'])
            check(n==active and int(d['owner'])==roster and (n,s) in receipts and receipts[n,s][0]==ident,'old or foreign piece')
            check(n not in outfits and 0<int(d['grade'])<=4 and 0<=int(d['slot'])<=5,'invalid trait edit')
            outfits[n]=d
        elif key=='PAID':
            n=int(d['act'])
            check(n in outfits and n not in paid and n in fees and int(d['owner'])==roster,'unexpected debit')
            check(outfits[n]['serial']==d['serial'] and outfits[n]['price']==d['cost'],'purchase changed')
            check(int(d['after'])>=0 and int(d['before'])-int(d['after'])==int(d['cost'])>0,'wrong debit')
            paid[n]=d
        elif key=='TIMES':
            n=int(d['act'])
            if n not in clock:clock[n]=[float(d[k]) for k in ('travel','combat','choiceReal')]
        elif key=='HISTORY':
            n=int(d['act']);at=n,int(d['level']),int(d['source']),int(d['power'])
            rank=int(d['rank']);check(n<=active and rank>0 and int(d['current'])>=rank,'missing power')
            check(at not in history or history[at]==rank,'changed rank')
            history[at]=rank
        elif key=='UPGRADED' and int(d['power'])>=0:
            ident=int(d['power'])
            ranks=[r for (a,l,s,q),r in history.items() if q==ident and a==1]
            raised=[r for (a,l,s,q),r in history.items() if q==ident and a>1 and r<=int(d['active'])]
            check(bool(ranks and raised and min(ranks)<max(raised)),'late upgrade without starting rank')
            if active==4:updated=True
        elif key=='REST':
            n=int(d['act']);check(n not in motions and n in stopped and n==active,'invalid departure')
            motions[n]=float(d['elapsed'].rstrip('s'))
        elif key=='PASS':
            if row.startswith('PASS Same hero, exact XP'):prior=1
            if row.startswith('PASS Real copies, trait rolls') and prior==1:prior=2
            if row.startswith('PASS Journal open during comparison'):armory=True
            if row.startswith('PASS Journal while editing tree'):tree=True
            if row.startswith('PASS Cancelled quote'):clear=True
            if row.startswith('PASS Confirmed exactly one Forge'):
                check(armory and clear and active not in fees,'forge order, cost or duplicate')
                fees.add(active)
            if row.startswith('PASS No time, healing'):
                if not trace[-1]['noEdit'] and not (trace[-1]['resume'] and active in fees and not armory):
                    check(active in fees and tree,'missing trait or talent')
                    changes+=1
            if row.startswith('PASS Normal draw with agreed roster'):normal+=1
            if row.startswith('PASS Every receipt and copy'):
                check(not readback and receipt_batch==set(receipts) and
                      all((part,site) in receipt_batch for part in range(1,active+1)
                          for site in (1,2,3,4)),'incomplete durable receipt')
                checked+=1;readback=True;receipt_batch.clear()
            if row.startswith('PASS Single ending after four deposits'):
                check(active==4 and readback and not receipt_batch,'ending without final deposit')
                finish+=1;readback=False
            if row.startswith('PASS Cold launch with four durable lots'):finish_restored=True
            if row.startswith('PASS Vault open after process restart'):
                check(finish_restored,'missing final read')
                vault_open=True
            if row.startswith('PASS Fresh game without inherited powers'):
                check(vault_open,'missing vault visit')
                fresh=True
        elif key=='TRAVEL':
            check(begun and not sealed and d['completed']=='1','incomplete travel')
            check(stop_visits==int(d['stopCount']),'wrong number of stops')
            sealed=True
        elif key=='DONE':
            check(begun and sealed and d['failed']=='0','unexpected interruption');begun=False
    insist(trace and not begun and checked==confirmation+finish and not readback and not receipt_batch,'incomplete trace')
    insist(normal==maps and offered,'unconfirmed map or missing choice')
    insist(starts==int(trace[0]['peer']<=1),'missing menu departure')
    insist(sorted(acts)==list(range(1,limit+1)),'act count')
    insist(sorted(halts)==list(range(1,min(limit,3)+1)),'halt count')
    insist(sorted(motions)==list(range(1,limit)),'departure count')
    insist(all((n,4) in receipts for n in acts),'missing boss receipt')
    insist(finish==int(limit==4),'victory count')
    insist(not request_vault or (finish_restored and vault_open and fresh),'cold launch required')
    insist(set(outfits)==set(paid),'missing proof of purchase')
    if limit==4 and roster==0 and trace[0]['peer']==0 and changes==3:insist(updated,'no late upgrade')
    return dict(seat=roster,seed=seed,visits=trace,entries=ordered,pairs=acts,clock=clock,rests=motions,changes=changes,
        halts={n:state(d) for n,d in halts.items()},haltReads=confirmation,returns=reopened,upgraded=updated,
        boundaries=boundaries,receiptsChecked=checked,parcels=[(n,s,*pair) for (n,s),pair in sorted(receipts.items())],victory=finish,vault=vault_open,fresh=fresh,paid=paid)
@lru_cache(maxsize=8)
def preview_option(fingerprint,override):
    # Through Editor25 all preview assets lived outside Content. From
    # Editor26 only a developer catalogue override mounts that worktree.
    pins=json.loads((ROOT/'QA/Results/2.0.0-alpha.26/Modules.json').read_text('utf8'))
    return bool(override) or fingerprint in {h for k,h in pins.items() if int(k.removeprefix('Editor'))<=25}


def module_bytes(fingerprint):
    insist(re.fullmatch('[A-F0-9]{64}',fingerprint) is not None,'invalid module signature')
    folder=ROOT/'Local/Phase6/Modules'/fingerprint
    binary=folder/'UnrealEditor-Sillage.dll'
    if not binary.exists():binary=ROOT/'Binaries/Win64/UnrealEditor-Sillage.dll'
    insist(hashlib.sha256(binary.read_bytes()).hexdigest().upper()==fingerprint,'changed study module')
    return fingerprint


def bind_session(case,path,content,header,peer):
    # Early studies predate session manifests. Never upgrade them silently.
    # Once any manifest exists, every session and every seat must agree.
    tag=path.stem[3:].rsplit('-',1)[0]
    meta=case/('Module-'+tag+'.json')
    if not meta.exists():
        insist(not any(case.glob('Module-*.json')),'missing session manifest')
        return None
    insist(meta.resolve().parent==case.resolve(),'unexpected manifest location')
    raw=meta.read_bytes()
    desc=json.loads(raw.decode('utf-8-sig'))
    insist(type(desc['players']) is int and peer in range(1,desc['players']+1) and
           desc['players']<=4 and desc['visit']>0,'bad session roster or identifier')
    insist(int(header['peer'])==(0 if desc['players']==1 else peer) and
           int(header['seed'])==desc['seed'],'session seed or seat changed')
    for key,arg in [('quick','fast'),('resume','resume'),('vault','openVault'),('keep','noEdit')]:
        insist(type(desc[key]) is bool and int(header[arg])==int(desc[key]),'wrong session mode '+key)
    insist(type(desc['editor']) is bool and type(desc['delay']) is bool,'bad session flags')
    commands=[line.split('LogInit: Command Line: ',1)[1].split() for line in content
              if 'LogInit: Command Line: ' in line]
    insist(len(commands)==1,'ambiguous process command')
    args=commands[0]
    for flag,number in [('JourneyVisit',desc['visit']),('JourneySeed',desc['seed']),
                        ('ChapterStage',desc['stage']),('JourneyExplore',desc.get('explore',0)),
                        ('CoopTest',peer if desc['players']>1 else 0),
                        ('PartySize',desc['players'] if desc['players']>1 else 0)]:
        values=[s for s in args if s.startswith('-'+flag+'=')]
        insist(values==(['-%s=%d'%(flag,number)] if number else []),'engine option '+flag)
    for flag,state in [('SkyTest',True),('Journey',True),('ArcPreview',preview_option(desc['hash'],desc['stage'])),
                       ('JourneyLarge',desc.get('large',False)),
                       ('SimLag',desc['delay'] and peer==2),('JourneyFast',desc['quick']),
                       ('InspectVault',desc['vault']),('ContinueJourney',desc['resume']),('KeepKit',desc['keep'])]:
        insist(args.count('-'+flag)==int(state),'engine flag '+flag)
    if 'language' in desc:
        lang=desc['language']
        insist(lang in ('fr','en') and type(desc['large']) is bool and
               [s for s in args if s.startswith('-SkyLang=')]==['-SkyLang='+lang],'invalid language flag')
        if desc['players']>1:lang='fr' if peer%2 else 'en'
        journal=[line.split('SKY JOURNAL ',1)[1] for line in content if 'SKY JOURNAL ' in line]
        previous=json.loads((ROOT/'QA/Results/2.0.0-alpha.26/Modules.json').read_text('utf8'))
        if desc['hash'] in {v for k,v in previous.items() if int(k.removeprefix('Editor'))<=15}:
            insist(not journal and not desc['large'] and desc['language']=='fr','unsupported control for older build')
        else:
            revision=(1 if desc['hash']==previous.get('Editor16') else
                      2 if desc['hash']==previous.get('Editor18') else
                      3 if desc['hash'] in (previous.get('Editor19'), previous.get('Editor20')) else 4)
            insist(journal==['controls=%d language=%s size=%d'%(revision,lang,2*desc['large'])],'wrong journal language or size')
    else:
        previous=json.loads((ROOT/'QA/Results/2.0.0-alpha.26/Modules.json').read_text('utf8'))
        insist(desc['hash'] in {v for k,v in previous.items() if int(k.removeprefix('Editor'))<=15},
               'missing display profile')
    insist(desc['editor'],'engine reader reserved for editor studies')
    digest=module_bytes(desc['hash'])
    pins=ROOT/'QA/Results/2.0.0-alpha.26/Modules.json'
    if pins.exists():
        known=json.loads(pins.read_text('utf8'))
        insist(digest in known.values(),'unregistered module')
    record=case/'Etapes/Build.json'
    if record.is_file():
        observed=json.loads(record.read_text('utf-8-sig'))
        insist(all(observed[k]==desc[k] for k in ('editor','stage','hash','seed')),'wrong observer build')
    return dict(sha256=hashlib.sha256(raw).hexdigest(),module=digest,stage=desc.get('published',desc['stage']),
                visit=desc['visit'],players=desc['players'],delay=desc['delay'],explore=desc.get('explore',0))


def resources(rows, stage, visit, editor, legacy=False):
    values=[fields(s) for s in rows if s.startswith('RESOURCE ')]
    expected=stage*3+37
    insist(len(values)==1 and 1<=stage<=12 and
           values[0]==dict(visit=str(visit),stage=str(stage),study=str(int(editor)),
                           rigs=str(0 if legacy else stage*3),signs=f'{expected}/{expected}',land=str(stage*10)),
           'incomplete or mismatched runtime assets')


def packaged_rows(case,peer,short,first=False):
    from ChapterPackage import check
    paths=sorted(case.glob('Module-*.json'))
    insist(paths,'missing Windows process manifest')
    tagset={f.stem.removeprefix('Module-') for f in paths}
    insist(tagset=={f.stem.removeprefix('Windows-') for f in case.glob('Windows-*.json')},'unbound package')
    rows=[];sources=[]
    if first:paths=paths[:1]
    for path in paths:
        tag=path.stem.removeprefix('Module-')
        insist(re.fullmatch(r'[0-9]{8}-[0-9]{6}',tag) and path.resolve().parent==case,'package session identity')
        raw=path.read_bytes()
        desc=json.loads(raw.decode('utf-8-sig'))
        players,visit,n=desc['players'],desc['visit'],desc['published']
        insist(1<=peer<=players<=4 and visit>0 and desc['editor'] is False and desc['quick'] is False
               and desc['stage']==0,'a Windows trace cannot be an editor study')
        code=check(case/('Windows-'+tag+'.json'),desc['hash'],n)
        insist(desc['package']==code,'different cooked content')
        trace=case/('Trace-%s-%d.log'%(tag,peer))
        stop=trace.with_suffix('.log.json')
        insist(trace.resolve().parent==case and stop.resolve().parent==case,'invalid log path')
        data=trace.read_bytes()
        digest=hashlib.sha256(data).hexdigest().upper()
        lines=data.decode('utf-8-sig').splitlines()
        insist(json.loads(stop.read_text('utf-8-sig'))==dict(peer=peer,visit=visit,exit=0,count=len(lines),
              hash=digest,package=code),'missing or unclean process receipt')
        insist(lines and lines[0].startswith('JOURNEY ') and sum(s.startswith('JOURNEY ') for s in lines)==1
               and lines[-1].startswith('DONE ') and fields(lines[-1])['failed']=='0','invalid Windows session')
        header=fields(lines[0])
        for name,expected in dict(peer=peer if players>1 else 0,seed=desc['seed'],fast=0,visit=visit,
                explore=desc['explore'],delay=int(desc['delay'] and peer==2),resume=int(desc['resume']),
                noEdit=int(desc['keep']),openVault=int(desc['vault']),normalRules=1).items():
            insist(int(header[name])==expected,'Windows option '+name)
        language=desc['language']
        insist(language in ('fr','en') and type(desc['large']) is bool and type(desc['delay']) is bool,
               'invalid Windows language or display size')
        if players>1:language='fr' if peer%2 else 'en'
        insist([s for s in lines if s.startswith('JOURNAL ')]==
               ['JOURNAL controls=4 language=%s size=%d'%(language,2*desc['large'])],
               'wrong Windows journal language or size')
        resources(lines,n,visit,False)
        bound=dict(sha256=hashlib.sha256(raw).hexdigest(),module=desc['hash'],stage=n,visit=visit,players=players,
                   delay=desc['delay'],explore=desc['explore'],windows=code)
        sources.append(dict(file=trace.relative_to(ROOT).as_posix(),sha256=digest.lower(),count=len(lines),session=bound))
        rows.extend(lines)
    insist(rows==short,'Windows log and per-process traces differ')
    return rows,dict(logs=sources,shortLines=len(short),engineLines=None,absentInShort=[])


def engine_rows(case,peer,short,first=False):
    if any(case.glob('Windows-*.json')) or any(case.glob('Trace-*.log.json')):
        return packaged_rows(case,peer,short,first)
    # FSky::Log emits each item independently to UE_LOG and run.log. Use
    # the complete engine stream, never patch a hole or filter out a failure.
    paths=sorted(p for p in case.glob('UE-*-%d.log'%peer)
                 if re.fullmatch(r'UE-[0-9]{8}-[0-9]{6}-'+str(peer)+r'\.log',p.name))
    insist(paths and all(p.resolve().parent==case for p in paths),'engine session not found')
    rows=[]; sources=[]
    if first:paths=paths[:1]
    for path in paths:
        raw=path.read_bytes()
        content=raw.decode('utf-8-sig').splitlines()
        marker='LogTemp: Display: SKY '
        run=[s.split(marker,1)[1] for s in content if marker in s]
        insist(run and run[0].startswith('JOURNEY ') and int(fields(run[0])['peer']) in
               ((0,1) if peer==1 else (peer,)),'wrong engine log')
        insist(sum(x.startswith('JOURNEY ') for x in run)==1 and run[-1].startswith('DONE ')
               and any('LogExit: Exiting.' in x for x in content) and
               not any('Fatal error:' in x or 'Assertion failed:' in x for x in content),'unclean engine exit')
        bound=bind_session(case,path,content,fields(run[0]),peer)
        if bound and 'visit' in fields(run[0]):
            insist(int(fields(run[0])['visit'])==bound['visit'],'run bound to another visit')
            resources(run,bound['stage'],bound['visit'],True)
        sources.append(dict(file=path.relative_to(ROOT).as_posix(),sha256=hashlib.sha256(raw).hexdigest(),
                            count=len(run),**({'session':bound} if bound else {})))
        rows.extend(run)
    # The shorter copy must be a strict in-order projection. A contradictory
    # line, extra event, missing engine line or different session is fatal.
    pointer=0; omitted=[]
    for index,item in enumerate(rows,1):
        if pointer<len(short) and short[pointer]==item:pointer+=1
        else:omitted.append(index)
    insist(pointer==len(short) and len(short)>0 and
           sum(s.startswith('JOURNEY ') for s in short)==len(paths),'divergent local and engine logs')
    return rows,dict(logs=sources,shortLines=len(short),engineLines=len(rows),absentInShort=omitted)


def inspect(directory,players,level,require_vault=False,strict=False,engine=False):
    case=(CASES/directory).resolve()
    insist(case.parent==CASES.resolve() and case.is_dir(),'unknown isolated case')
    base=case/'Saved/BancEssai';seats=set();people=[];builds=[]
    for peer in range(1,players+1):
        path=(base if players==1 else base/('Peer'+str(peer)))/'run.log'
        rows=path.read_text('utf-8-sig').splitlines()
        if engine:rows,origin=engine_rows(case,peer,rows)
        who=account(rows,level,require_vault,strict)
        if engine:
            who['engine']=origin
            cohort=[entry['session'] for entry in origin['logs'] if 'session' in entry]
            if cohort:
                insist(len(cohort)==len(origin['logs']) and all(m['players']==players for m in cohort),
                       'incomplete session coverage')
                insist(len({(m['module'],m['stage'],m.get('windows')) for m in cohort})==1 and
                       len({m['visit'] for m in cohort})==len(cohort),'changed build or duplicated visit')
                if builds:insist(builds==cohort,'sessions differ between seats')
                builds=cohort
        who.update(file=path.relative_to(ROOT).as_posix(),sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        insist(who['seat'] not in seats and who['seat'] in range(players),'dupe seat');seats.add(who['seat'])
        if people:
            for k in ('seed','pairs'):insist(people[0][k]==who[k],'world changed at guest')
            for n,data in who['halts'].items():insist(people[0]['halts'][n][:3]==data[:3],'shared XP')
        people.append(who)
    return dict(case=directory,players=players,chapters=level,people=people)
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('case')
    parser.add_argument('--players',type=int,choices=range(1,5),default=1)
    parser.add_argument('--through',type=int,choices=range(1,5),default=4)
    parser.add_argument('--vault',action='store_true')
    parser.add_argument('--normal-speed',action='store_true')
    parser.add_argument('--engine',action='store_true',help='check engine and local logs or verify the Windows package and archived process logs')
    result=parser.parse_args()
    print(json.dumps(inspect(result.case,result.players,result.through,result.vault,result.normal_speed,result.engine),indent=2))
