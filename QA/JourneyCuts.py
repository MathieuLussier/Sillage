"""Real interrupted-write experiments, run ONLY on disposable solo archives.

Before or after a deposit, or during an offer, preserve the full previous record and
a copy of the next write missing its last byte. Both records are intact
on map entry and at the end of a paid halt. No field in a
valid ledger is changed, and no result is inferred from a prepared fixture.
"""
import argparse
import hashlib
import json
import os
import struct
from JourneyBooks import CASES, ROOT, fields, insist, pair, verify_module
from JourneyRecovery import SIDECARS
from JourneySteps import archive, snapshots, run_state, equipment, vital_transition
from JourneyProof import progression, engine_rows

PIN = ROOT / 'QA/Results/2.0.0-alpha.26/Modules.json'


def preflight(args):
    insist(os.environ.get('SILLAGE_QA_LOCAL') == '1', 'local QA only')
    base = (CASES / args.source).resolve()
    output = (CASES / args.case).resolve()
    insist(base.parent == output.parent == CASES.resolve() and args.source.startswith('A01-')
           and args.case.startswith('A01-Cut') and base != output, 'isolated case only')
    folder = base / 'Etapes'
    runner = json.loads((folder/'Build.json').read_text('utf-8-sig'))
    modules = json.loads(PIN.read_text('utf8'))
    if runner['editor']:
        insist(runner['hash'] in modules.values(), 'unknown recording')
        verify_module(runner['hash'], archived=args.mode=='audit')
    else:
        from ChapterPackage import check
        recorded = sorted(base.glob('Windows-*.json'))
        insist(runner['stage'] == 0 and runner['published'] in range(4,13) and recorded and
               all(check(p,runner['hash'],runner['published']) == runner['package'] for p in recorded),
               'Windows package does not match source snapshots')
    records = snapshots(base)
    n = args.act
    deposit = next(x for x in records if x.cleared == n)
    if args.point == 'after':
        chosen = deposit
        following = next(x for x in records if x.serial == chosen.serial+1)
        insist(chosen.active and chosen.game==following.game and chosen.act==n and not chosen.reward and
               chosen.cleared==n and (n,4) in chosen.copies and not chosen.profile[1] and
               not chosen.lots[n][4] and following.cleared==n and following.profile[1]==int(n==4),
               'not an initial deposit followed by a distinct edit or finish')
        return base,output,runner,chosen,following if n==4 else chosen
    if args.point == 'halt':
        insist(n in (1, 2, 3), 'no halt at victory')
        arrival = next(x for x in records if x.act == n+1)
        chosen = next(x for x in records if x.serial == arrival.serial-1)
        insist(chosen.seed == runner['seed'] and chosen.game == deposit.game == arrival.game and chosen.active
               and chosen.act == chosen.cleared == n and chosen.lots[n][4] == 3, 'incomplete proposal')
        insist(chosen.progress == deposit.progress and chosen.profile[0] < deposit.profile[0]
               and chosen.cooldowns == deposit.cooldowns and chosen.journal == deposit.journal == arrival.journal
               and chosen.profile == arrival.profile and chosen.signature() == arrival.signature(), 'unpaid edit')
        insist(chosen.kit != arrival.kit == chosen.outfits[n] and chosen.talents != arrival.talents,
               'no changed equipment and talents')
        equipment(arrival, arrival.kit)
        vital_transition(chosen, arrival)
        destination = next(x for x in records if x.cleared == n+1 and x.profile[1] == int(n == 3))
        return base, output, runner, chosen, destination
    if args.point == 'pending':
        chosen, = [x for x in records if x.act == n and x.reward]
        pending_evidence(base, chosen, records)
    elif args.point == 'entry':
        insist(n > 1, 'no earlier halt')
        chosen = next(x for x in records if x.act == n)
        ready = next(x for x in records if x.serial == chosen.serial-1)
        insist(ready.act == ready.cleared == n-1 and ready.active and
               ready.progress[:4] == chosen.progress[:4] and ready.journal == chosen.journal and
               ready.cooldowns == chosen.cooldowns and chosen.alive[0] <= ready.alive[0] and
               ready.signature() == chosen.signature() and ready.profile == chosen.profile,
               'not the first save after the halt')
        if ready.lots[n-1][4]:
            insist(ready.outfits[n-1] == chosen.kit, 'unconfirmed entry loadout')
        else:
            insist(ready.kit == chosen.kit, 'automatic loadout change')
    else:
        chosen = next(x for x in records if x.serial == deposit.serial-1)
    insist(chosen.seed == runner['seed'] and chosen.game == deposit.game and chosen.active
           and chosen.act == n and chosen.cleared == n-1 and not chosen.profile[1], 'pre-deposit state')
    if n < 4:
        destination = deposit
    else:
        destination = next(x for x in records if x.profile[1] == 1)
    return base, output, runner, chosen, destination


def pending_evidence(base, b, books):
    earlier, = [x for x in books if x.serial == b.serial - 1]
    settled, = [x for x in books if x.serial == b.serial + 1]
    insist(b.reward == 1 and not b.dead and b.gift == 0 and b.active and not earlier.reward
           and earlier.level+1 == b.level and b.earned == earlier.earned and b.journal == earlier.journal,
           'missing new level')
    insist(settled.level == b.level and settled.earned == b.earned+1 and not settled.reward
           and settled.journal[:-1] == b.journal and b.xp == settled.xp and b.clock == settled.clock,
           'pending choice not settled exactly once')
    last = b.bosses == earlier.bosses+1
    insist(settled.cleared == b.cleared+int(last) and settled.bosses == b.bosses,
           'pending reward and deposit order')
    if last:
        insist(b.bosses == b.act and b.kills == earlier.kills+1 and not any(b.battle) and b.act not in b.lots
               and (b.act, 4) in settled.copies and b.profile[0] < settled.profile[0], 'last kill entitlement')
    else:
        insist(b.bosses == earlier.bosses and b.signature() == settled.signature(), 'reward during exploration')
    rows = (base/'AvantCoffre/run.log').read_text('utf-8-sig').splitlines()
    token = ((b.act-1)<<20) + b.level
    offer, = [fields(row) for row in rows if row.startswith('OFFER ') and int(fields(row)['token']) == token]
    index, ident = int(offer['choice']), int(offer['id'])
    record = settled.journal[-1]
    insist(0 <= index < 3 and ident == b.hand[index] and int(offer['type']) == b.gift
           and record[:2] == (b.level, ident) and record[3:] == (0, b.act<<4), 'different card')
    return dict(prior=earlier.serial, pending=b.serial, after=settled.serial, lastHit=last, hand=b.hand,
                kills=(earlier.kills, b.kills), bosses=(earlier.bosses, b.bosses), xp=b.xp,
                offer=offer, choice=record, original=settled.digest)


def prepare(args):
    base, output, runner, chosen, destination = preflight(args)
    insist(not output.exists(), 'keep existing proof')
    main = output/'Saved/BancEssai'
    main.mkdir(parents=True, exist_ok=False)
    for serial in (chosen.serial, chosen.serial + (1 if args.point in ('before', 'pending', 'after') else -1)):
        leaf = 'A.sav' if serial & 1 else 'B.sav'
        snapshot = base / 'Etapes' / ('%06d-%s' % (serial, leaf))
        data = snapshot.read_bytes()
        if serial > chosen.serial:
            data = data[:-1]
        with (main/leaf).open('xb') as target:
            target.write(data)
    for name in SIDECARS:
        source = base / 'Saved/BancEssai' / name
        if source.exists():
            with (main/name).open('xb') as target:
                target.write(source.read_bytes())
    proof = dict(source=args.source, act=args.act, point=args.point, seed=runner['seed'],
                 stage=runner['stage'], editor=runner['hash'], restored=run_state(chosen),
                 expected=run_state(destination))
    with (output/'Avant.json').open('x', encoding='utf8') as target:
        json.dump(proof, target, indent=2)
    print('isolated', args.point, 'in', args.act, chosen.serial, 'through deposit', destination.serial)


def halt_check(args, output, tried, older, expected, rows):
    n = args.act
    rows, logs = engine_rows(output, 1, rows)
    insist(len(logs['logs']) == 1 and not logs['absentInShort'], 'incomplete engine evidence')
    def data(kind):
        return [fields(row) for row in rows if row.startswith(kind+' ')]
    request, = data('JOURNEY')
    insist(request['resume'] == request['noEdit'] == '1' and request['openVault'] == '0' and
           int(request['fast']) == int('windows' not in logs['logs'][0]['session']),
           'new edit or fresh run')
    started, = data('PLAY')
    insist(int(started['seed']) == older.seed and int(started['pilot']) == older.hero and
           int(started['tick']) == older.clock[1], 'wrong saved hero')
    previous, arrival = data('ENTRY')
    stops = data('STOP')
    insist([int(d['act']) for d in stops] == ([n, n+1] if n < 3 else [n]), 'missing halt')
    insist(int(stops[0]['balance']) == older.profile[0] and
           int(stops[0]['copy']) == older.copies[n, 4].serial, 'wrong initial receipt')
    for i, row in enumerate((previous, arrival)):
        insist(int(row['seed']) == older.seed and int(row['seat']) == 0 and int(row['act']) == n+i and
               int(row['tree']) == (older.outfits[n][0] if i else older.talents), 'wrong preparation')
        insist(row['t'] == stops[0]['t'] == '%d:%d' % older.clock and progression(row) == progression(stops[0])
               and int(row['level']) == older.level and int(row['choices']) == older.earned
               and struct.pack('<ff', float(row['xp']), float(row['need'])) == struct.pack('<ff', *older.xp),
               'change before first gain')
    rest, = data('REST')
    insist(int(rest['act']) == n and not data('PAID') and not data('OUTFIT') and data('OFFER')
           and all(int(x['act']) == n+1 for x in data('OFFER')), 'replayed offer or payment')
    for message, count in [('PASS Real copies, trait rolls', 1), ('PASS Same hero, exact XP', 1),
                            ('PASS Confirmed exactly one Forge', 0), ('PASS Every receipt', 2),
                            ('PASS No time, healing', len(stops)), ('PASS Single ending', int(n == 3))]:
        insist(sum(row.startswith(message) for row in rows) == count, message)
    end, = data('DONE')
    result, = data('TRAVEL')
    insist(end['failed'] == '0' and result['completed'] == '1' and int(result['stopCount']) == len(stops),
           'unclean exit')
    _, actual = pair(tried)
    insist(actual.serial > older.serial and actual.seed == older.seed and actual.game == older.game
           and actual.active == expected.active and actual.cleared == actual.act == n+1, 'destination')
    insist(actual.kit == older.outfits[n] == expected.kit and actual.journal == expected.journal and
           actual.journal[:older.earned] == older.journal, 'changed gear or history')
    insist(actual.profile_core == expected.profile_core and actual.signature() == expected.signature() and
           actual.purse == expected.purse and actual.spoils == expected.spoils, 'wrong final ledger')
    insist(actual.progress == expected.progress and actual.cooldowns == expected.cooldowns and
           actual.credited == expected.credited, 'different continuation')
    return dict(act=n, point='halt', loaded=older.serial, arrival=arrival, previous=previous,
                stops=stops, engine=logs, expected=run_state(expected), completed=run_state(actual),
                ledger=actual.summary())


def check(args):
    base, output, runner, older, expected = preflight(args)
    tried = output/'Saved/BancEssai'
    lines = (tried/'run.log').read_text('utf-8-sig').splitlines()
    insist(not any(row.startswith(('FAIL ', 'INTERRUPTED ')) for row in lines), 'process error')
    prepared = json.loads((output/'Avant.json').read_text('utf8'))
    insist(prepared['restored']['sha256'] == older.digest and prepared['expected']['sha256'] == expected.digest,
           'changed archive')
    if args.point=='after' or not runner['editor'] or any(output.glob('Module-*.json')):
        checked, origin = engine_rows(output,1,lines)
        insist(lines == checked and len(origin['logs'])==1,'incomplete restored process')
        stamp = origin['logs'][0]['session']
        insist(stamp['module']==runner['hash'] and stamp.get('windows','')==runner.get('package',''),
               'restored in wrong binary')
    seen = [fields(x) for x in lines if x.startswith('OPEN ')]
    insist(len(seen) == 1 and int(seen[0]['serial']) == older.serial and
           int(seen[0]['bad']) == int(args.point in ('before', 'pending', 'after')), 'wrong fallback')
    if args.point == 'halt':
        report = halt_check(args, output, tried, older, expected, lines)
        if args.mode == 'audit':
            insist(json.loads((output/'Apres.json').read_text('utf8')) == json.loads(json.dumps(report)),
                   'changed halt report')
            return report
        with (output/'Apres.json').open('x', encoding='utf8') as target:
            json.dump(report, target, indent=2)
        print('PASS paid halt', args.act, 'arrival', report['arrival']['t'], 'through', expected.act)
        return
    insist(sum(x.startswith('PASS Every receipt and copy') for x in lines) == 1, 'receipt count')
    insist(sum(x.startswith('PASS Single ending after four deposits') for x in lines) == int(args.act == 4),
           'ending count')
    insist(sum(x.startswith('STOP ') for x in lines) == int(args.act != 4), 'unexpected halt')
    insist(sum(x.startswith('DONE ') and x.endswith('failed=0') for x in lines) == 1, 'incomplete run')
    visits = [fields(x) for x in lines if x.startswith('ENTRY ')]
    insist(len(visits) == 1 and int(visits[0]['act']) == args.act and int(visits[0]['seed']) == older.seed,
           'different world')
    played, = [fields(x) for x in lines if x.startswith('PLAY ')]
    insist((int(played['seed']), int(played['pilot']), int(played['tick'])) ==
           (older.seed, older.hero, older.clock[1]), 'wrong initial clock or hero')
    seconds, tick = map(int, visits[0]['t'].split(':'))
    observed = seconds*60+tick - (older.clock[0]*60+older.clock[1])
    # Timed level-up cards suspend the simulation immediately, even on a
    # resumed boss death. There cannot be a single free step while pending.
    expected_steps = 0 if older.reward or args.point == 'after' else (8 if runner['editor'] else 1)
    insist(observed == expected_steps, 'elapsed steps before first sample')
    if args.point == 'after':
        insist(not any(x.startswith(('OFFER ', 'OUTFIT ', 'PAID ', 'REST ')) for x in lines),
               'offer replay, extra transaction or departure after completed deposit')
        insist(older.copies==expected.copies and older.journal==expected.journal and
               older.purse==expected.purse and older.credited==expected.credited, 'new gain after deposit')
    if args.point in ('entry','after') or older.reward:
        entry = visits[0]
        insist(int(entry['level']) == older.level and int(entry['choices']) == older.earned
               and int(entry['tree']) == older.talents and
               struct.pack('<ff', float(entry['xp']), float(entry['need'])) == struct.pack('<ff', *older.xp),
               'state missing on entry')
    _, b = pair(tried)
    insist(b.serial > older.serial and b.game == expected.game and b.seed == expected.seed, 'identity')
    insist(b.signature() == expected.signature() and b.profile_core == expected.profile_core,
           'wrong goods, purchase or permanent progression')
    insist(b.progress == expected.progress and b.kit == expected.kit and b.cooldowns == expected.cooldowns,
           'changed hero after resume')
    insist(b.journal == expected.journal and b.purse == expected.purse and b.spoils == expected.spoils,
           'different choices or entitlement')
    insist(b.active == expected.active and b.act == b.cleared == args.act, 'ending')
    report = dict(act=args.act, point=args.point, loaded=older.serial, rejected=int(seen[0]['bad']),
                  completed=run_state(b), ledger=b.summary())
    if older.reward:
        hand = pending_evidence(base, older, snapshots(base))
        offered = [fields(row) for row in lines if row.startswith('OFFER ')]
        insist(offered and offered[0] == hand['offer'] and len({d['token'] for d in offered}) == len(offered),
               'changed or repeated choice')
        insist(not b.reward and b.journal[older.earned] == hand['choice'], 'first level not applied')
        if hand['lastHit']:
            insist(len(offered) == 1 and b.clock == older.clock and b.xp == older.xp
                   and b.earned == older.earned+1 and b.cleared == older.cleared+1, 'last hit credited twice')
        report['hand'] = hand
    if args.mode == 'audit':
        insist(json.loads((output/'Apres.json').read_text('utf8')) == json.loads(json.dumps(report)),
               'recorded proof no longer matches')
        return dict(act=args.act, point=args.point, seed=older.seed, initial=run_state(older),
                    observedAfter=observed, expectedSerial=expected.serial, verified=report,
                    trace=hashlib.sha256((tried/'run.log').read_bytes()).hexdigest())
    with (output/'Apres.json').open('x', encoding='utf8') as target:
        json.dump(report, target, indent=2)
    print('PASS', args.point, args.act, b.progress, 'choices', b.earned, 'finds', len(b.copies))


def matrix(source, series):
    """Re-audit the independent restart points without starting a game.

    A last-hit offer can be the last save before the deposit. Credit
    the case once. The next record must show the items but no victory.
    """
    base = (CASES/source).resolve()
    root = CASES.resolve()
    insist(base.parent==root and source.startswith('A01-') and series.startswith('A01-Cut')
           and (CASES/series).resolve().parent==root and os.environ.get('SILLAGE_QA_LOCAL')=='1',
           'use an isolated series')
    runner = json.loads((base/'Etapes/Build.json').read_text('utf-8-sig'))
    study = archive(source,runner.get('published',runner['stage']),False)
    coordinates = [('before',1,4),('after',1,4),('halt',1,3),('entry',2,4)]
    starts = set()
    cases = []
    last_hit = []
    visits = set()
    for point, first, final in coordinates:
        for n in range(first,final+1):
            name = '%s-%s%d' % (series,point,n)
            args = argparse.Namespace(source=source, case=name, point=point, act=n, mode='audit')
            data = check(args)
            report = data if point=='halt' else data['verified']
            folder = CASES/name
            detail = folder/'Apres.json'
            insist(detail.resolve().parent==folder.resolve(), 'case path')
            visit, = folder.glob('Module-*.json')
            meta = json.loads(visit.read_text('utf-8-sig'))
            insist(meta['resume'] and meta['keep'] and not meta['vault'] and not meta['delay']
                   and meta['players']==1 and meta['hash']==runner['hash'] and meta['seed']==runner['seed']
                   and meta['published']==runner['published'] and meta['editor']==meta['quick']==runner['editor']
                   and meta['visit'] not in visits and meta['visit']>0, 'reused or inconsistent process')
            visits.add(meta['visit'])
            loaded = report['loaded']
            insist(loaded not in starts, 'same restart counted twice')
            starts.add(loaded)
            if report.get('hand',{}).get('lastHit'):
                last_hit.append(name)
            final_state = report['completed']
            cases.append(dict(name=name,point=point,act=n,fromSerial=loaded,
                        through=final_state['paid'],resumeLevel=final_state['level'],
                        xp=final_state['xp'],choices=final_state['choices'],balance=final_state['balance'],
                        finished=not final_state['active'],file=detail.relative_to(ROOT).as_posix(),
                        sha256=hashlib.sha256(detail.read_bytes()).hexdigest(),book=final_state['sha256']))
    insist(len(cases)==len(starts)==len(visits)==14 and last_hit, 'incomplete series or missing last-hit offer')
    for a,b in zip(cases[:4],cases[4:8]):
        insist(a['fromSerial']+1==b['fromSerial'] and a['act']==b['act']==a['through']==b['through']
               and a['finished']==b['finished']==(a['act']==4), 'incomplete deposit boundary')
        for key in ('resumeLevel','xp','choices','balance'):
            insist(a[key]==b[key], 'pre/post deposit '+key)
    for a,b in zip(cases[8:11],cases[11:]):
        insist(a['fromSerial']+1==b['fromSerial'] and a['act']+1==b['act']==a['through']==b['through'],
               'incomplete map change')
        for key in ('resumeLevel','xp','choices','balance','finished'):
            insist(a[key]==b[key], 'halt vs entry '+key)
    return dict(source=source,build=runner,stored=study['stored'],sessions=len(visits),lastHit=last_hit,cases=cases)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('mode', choices=('prepare', 'check', 'audit', 'matrix'))
    parser.add_argument('source')
    parser.add_argument('case')
    parser.add_argument('point', nargs='?', choices=('before', 'after', 'entry', 'pending', 'halt'))
    parser.add_argument('act', nargs='?', type=int, choices=range(1,5))
    args = parser.parse_args()
    if args.mode == 'matrix':
        insist(args.point is None and args.act is None, 'matrix needs only the source and the series')
        print(json.dumps(matrix(args.source,args.case),indent=2))
        raise SystemExit(0)
    insist(args.point is not None and args.act is not None, 'missing point or act')
    result = (prepare if args.mode == 'prepare' else check)(args)
    if args.mode == 'audit':
        print(json.dumps(result, indent=2))
