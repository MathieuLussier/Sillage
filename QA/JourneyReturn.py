"""Verify the isolated guest crash/rejoin across an already saved duo halt.

Restrict inputs to the archived QA fixture. Copy only its two local identities,
ledgers and sidecars. Never copy a lobby ticket, personal profile or Epic settings.
"""
import argparse
import hashlib
import json
import os
import struct
import zlib
from JourneyBooks import CASES, fields, insist, owner_state, pair
from JourneyForge import replay
from JourneySteps import equipment
from JourneyProof import engine_rows, inspect, progression
from ChapterSeeds import draw

SOURCE = CASES / 'A01-Duo1/Saved/BancEssai'
FILES = ('A.sav', 'B.sav', 'Peer.txt', 'Name.txt', 'Company.sav', 'Talents.sav', 'Interface.sav')


def real_halt(name):
    """Two fresh profiles. Bind the stopped simulation to its own process logs."""
    case = (CASES / name).resolve()
    insist(case.parent == CASES.resolve() and case.name == name and name.startswith('A01-'),
           'expected an isolated, paid duo')
    proof = inspect(name, 2, 1, False, True, True)
    home = case/'Saved/BancEssai'
    people = []
    group = (home/'Peer1/Company.sav').read_bytes()
    for seat, person in enumerate(proof['people']):
        who = home/('Peer%d' % (seat+1))
        _, book = pair(who)
        insist(person['seat'] == seat and int(person['seed']) == 917 and person['changes'] == 1 and
               not person['visits'][0]['fast'] and not person['visits'][0]['resume'], 'fresh paid duo required')
        request, = person['engine']['logs']
        run = request['session']
        insist(run['players'] == 2 and run['stage'] >= 2, 'wrong player count or stage')
        rows, _ = engine_rows(case,seat+1,(who/'run.log').read_text('utf-8-sig').splitlines())
        halt, = [fields(row) for row in rows if row.startswith('STOP ')]
        ready = dict(halt)
        debit = person['paid'][1]
        insist(int(debit['serial']) == int(halt['copy']) == 4 and
               int(debit['before']) == int(halt['balance']) == int(halt['shards']) and
               int(debit['cost']) == 120, 'expected the first paid boss piece')
        ready['balance'] = debit['after']
        goods, choices, money = owner_state(group, seat, 917, group[8:24], settled=1)
        hero, = struct.unpack_from('<i',group,256+(seat+1)*61716+8)
        kills, = struct.unpack_from('<i',group,256+32)
        insist(hero == (3,8)[seat] and book.mastery[hero] == sum(book.mastery) == kills and
               book.profile == (int(debit['after']),0,kills,1), 'first payment or mastery')
        insist(book.lots == {1:(group[8:24],seat,money[0],kills,3)} and
               money == (int(halt['balance']),0,0,0) and len(choices) == int(halt['choices']), 'host credit')
        insist({k:c.kind for k,c in book.copies.items()} == {k:v for k,v in goods.items() if v[0]},
               'personal items do not match the group')
        book.origin(917, seat, (4,))
        insist(book.revision == 6 and book.inventory[4] == replay(book.copies[1,4],5,120) and
               book.outfits[1][0] == book.trees[hero] == 2 and book.active_copies[hero] == book.plans[1] and
               4 in book.plans[1], 'changed piece or talent')
        equipment(book,book.outfits[1])
        people.append(dict(ready=ready, sha256=book.digest))
    insist(progression(people[0]['ready']) == progression(people[1]['ready']) and
           people[0]['ready']['t'] == people[1]['ready']['t'], 'divergent halts')
    return dict(name=name, people=people, stage=run['stage'], module=run['module'], package=run.get('windows'))


def parent_halt(before):
    if 'fixture' not in before:
        return SOURCE
    record = before['fixture']
    insist(real_halt(record['name']) == record, 'changed original duo')
    return CASES/record['name']/'Saved/BancEssai'


def stop_fields(before, folder, peer):
    if 'fixture' in before:
        return before['fixture']['people'][peer-1]['ready']
    return [fields(x) for x in (folder/'run.log').read_text('utf-8-sig').splitlines() if x.startswith('STOP ')][-1]


def checkpoint(path, online=None, fixture=None):
    raw = path.read_bytes()
    insist(len(raw) == 309404 and struct.unpack_from('<II', raw) == (0x53475631, 2014), '2014 layout')
    insist(zlib.crc32(raw[:-4]) == struct.unpack_from('<I', raw, len(raw)-4)[0], 'company header')
    insist(struct.unpack_from('<ii', raw, 104) == (3, 0), 'two registered seats and no ending')
    mask, active, count = struct.unpack_from('<iii', raw, 256 + 61716 * 5 + 4 * 32)
    insist(mask in (1, 3) and count == mask.bit_count() and not active, 'checkpoint seat count')
    if online is not None:
        insist(mask == online, 'presence of the guest')
    runs = []
    stage = fixture['stage'] if fixture else 3
    ref = fixture['people'][0]['ready'] if fixture else None
    clock = tuple(map(int,ref['t'].split(':'))) if ref else (364,44)
    level = int(ref['level']) if ref else 9
    size = int(ref['choices']) if ref else 8
    for index in range(3):  # world, then the two original characters
        j = 256 + 61716 * index
        c = j + 59448
        insist(struct.unpack_from('<I', raw, j)[0] == 917 and raw[c:c+16] == raw[8:24], 'party or seed')
        insist(struct.unpack_from('<4B', raw, c+16) == (1, 1, *draw(917,1,stage)[:2]), 'changed world')
        # Team::view reads the clock from world and the private inventory
        # from heroes[seat]. Only world advances the simulation clock.
        if not index:
            insist(struct.unpack_from('<2i', raw, j+24) == clock, 'time elapsed')
        insist(raw[j+80:j+88] == raw[256+80:256+88] and struct.unpack_from('<i', raw, j+48)[0] == level,
               'halt XP or level')
        insist(struct.unpack_from('<H', raw, c+344)[0] == size, 'journal length')
        if ref:
            insist((raw[j+80:j+84].hex(),raw[j+84:j+88].hex()) == progression(ref)[1:3], 'exact XP')
        # No input time, health, progress, equipment or personal history may
        # change while the party is stopped. Connection state is outside Run.
        runs.append(hashlib.sha256(raw[j:j+61716]).hexdigest())
    return dict(online=mask, runDigests=runs, session=raw[8:24].hex(), sha256=hashlib.sha256(raw).hexdigest())


def prepare(case, base, name=None):
    insist(not case.exists(), 'preserve prior evidence')
    fixture = real_halt(name) if name else None
    source = CASES/name/'Saved/BancEssai' if name else SOURCE
    report = checkpoint(source / 'Peer1/Company.sav', 3, fixture)
    if fixture:
        report['fixture'] = fixture
    report['owners'] = []
    for peer in ('Peer1', 'Peer2'):
        src, dest = source / peer, base / peer
        _, last = pair(src)
        insist(last.lots[1][0].hex() == report['session'] and len(last.lots) == 1, 'source receipt')
        if not fixture:
            insist(last.lots[1][4] == 3 and last.profile == (44, 0, 620, 1), 'expected paid receipt')
        last.origin(917, last.lots[1][1], (4,))
        report['owners'].append(last.summary())
        dest.mkdir(parents=True, exist_ok=False)
        for leaf in FILES:
            path = src / leaf
            if path.is_file():
                insist(path.resolve().parent == src.resolve(), 'unexpected path')
                with (dest / leaf).open('xb') as output:
                    output.write(path.read_bytes())
    with (case / 'Source.json').open('x', encoding='utf8') as output:
        json.dump(report, output, indent=2)
    print('Isolated copy, two paid preparations, no new campaign')


def missing_host(case, base, resumed):
    before = json.loads((case / 'Source.json').read_text('utf8'))
    lost = case / 'ApresCoupure'
    original = parent_halt(before)
    interrupted = checkpoint(lost/'Peer1/Company.sav', fixture=before.get('fixture'))
    insist(before['runDigests'] == interrupted['runDigests'] and before['session'] == interrupted['session'],
           'world or hero changed when closing host')
    result = dict(checkpoint=interrupted, owners=[])
    for peer in (1, 2):
        who = 'Peer%d' % peer
        _, source = pair(original / who)
        _, stopped = pair(lost / who)
        initial = (lost/who/'run.log').read_text('utf-8-sig').splitlines()
        ref = stop_fields(before, original/who, peer)
        insist([fields(x) for x in initial if x.startswith('STOP ')] == [ref], 'wrong halt at interruption')
        insist(sum(x.startswith('ENTRY ') for x in initial) == 1, 'second departure')
        insist(not any(x.startswith(('REST ', 'END ', 'OFFER ', 'INTERRUPTED ')) for x in initial),
               'unexpected outcome')
        failures = [x for x in initial if x.startswith('FAIL ')]
        insist(failures == (['FAIL Lost active party'] if peer == 2 else []), 'unexpected process failure')
        insist(sum(x.startswith('TRAVEL completed=0') for x in initial) == int(peer == 2), 'loss not recorded')
        insist(not any(x.startswith('TRAVEL completed=1') for x in initial), 'false completion')
        insist(source.digest == before['owners'][peer-1]['sha256'] and source.signature() == stopped.signature()
               and source.profile == stopped.profile, 'changed owner on interruption')
        owner = dict(seat=peer-1, interrupted=stopped.summary(), failures=failures)
        if resumed:
            _, closed = pair(base / who)
            full = (base/who/'run.log').read_text('utf-8-sig').splitlines()
            insist(full[:len(initial)] == initial, 'missing initial session')
            rows = full[len(initial):]
            insist([fields(x) for x in rows if x.startswith('STOP ')] == [ref], 'halt after return')
            entry, = [fields(x) for x in rows if x.startswith('ENTRY ')]
            insist(entry['seat'] == str(peer-1) and entry['act'] == '1' and entry['seed'] == '917'
                   and entry['t'] == ref['t'] and progression(entry) == progression(ref), 'changed hero or time')
            insist(sum(x.startswith('PASS Personal receipt acknowledged') for x in rows) == 1 and
                   sum(x.startswith('TRAVEL completed=1') for x in rows) == 1 and
                   sum(x.startswith('DONE ') and x.endswith('failed=0') for x in rows) == 1, 'incomplete return')
            insist(not any(x.startswith(('REST ', 'END ', 'OFFER ', 'FAIL ', 'INTERRUPTED ')) for x in rows),
                   'unexpected action after return')
            insist((original/who/'Peer.txt').read_bytes() == (base/who/'Peer.txt').read_bytes(), 'peer changed')
            insist(closed.signature() == source.signature() and closed.profile == source.profile
                   and closed.serial > stopped.serial, 'lost deposit or duplicated debit')
            owner.update(recovered=closed.summary(), state=ref)
        result['owners'].append(owner)
    if resumed:
        final = checkpoint(base/'Peer1/Company.sav', fixture=before.get('fixture'))
        insist(final['runDigests'] == interrupted['runDigests'] and final['session'] == interrupted['session'],
               'changed after reopening host')
        result['reopened'] = final
    with (case/('RetourHote.json' if resumed else 'SansHote.json')).open('x', encoding='utf8') as report:
        json.dump(result, report, indent=2)
    print('PASS closed host, same world, both owners and no duplicated debits. Reopened:', resumed)


def verify(case, base, mode):
    before = json.loads((case / 'Source.json').read_text('utf8'))
    source = parent_halt(before)
    proof = checkpoint(case / 'Seul.sav', 1, before.get('fixture'))
    insist(before['runDigests'] == proof['runDigests'] and before['session'] == proof['session'],
           'simulation changed in absence')
    if mode == 'alone':
        print('PASS host still at halt, two registered heroes and only one connected')
        return
    end = checkpoint(base / 'Peer1/Company.sav', fixture=before.get('fixture'))
    insist(proof['runDigests'] == end['runDigests'] and proof['session'] == end['session'],
           'simulation changed on return')
    people = []
    for peer in (1, 2):
        who = 'Peer%d' % peer
        src, dest = source / who, base / who
        _, previous = pair(src)
        _, current = pair(dest)
        insist(previous.digest == before['owners'][peer-1]['sha256'], 'source changed')
        insist(current.profile == previous.profile and current.signature() == previous.signature(),
               'duplicate payment, copy, plan, trait or gear')
        insist(current.serial > previous.serial, 'no further persistence')
        insist((src / 'Peer.txt').read_bytes() == (dest / 'Peer.txt').read_bytes(), 'different local user')
        rows = (dest / 'run.log').read_text('utf-8-sig').splitlines()
        stops = [fields(row) for row in rows if row.startswith('STOP ')]
        entries = [fields(row) for row in rows if row.startswith('ENTRY ')]
        old = stop_fields(before, src, peer)
        insist(len(stops) == len(entries) == peer, 'unexpected number of processes')
        insist(all(row == old for row in stops), 'halt changed')
        for e in entries:
            insist(e['t'] == old['t'] and progression(e) == progression(old), 'lost progression')
            insist(int(e['seat']) == peer-1 and e['seed'] == '917' and e['act'] == '1', 'different seat')
        insist(all(not row.startswith(('FAIL ', 'INTERRUPTED ', 'OFFER ', 'REST ')) for row in rows), 'unexpected action')
        insist(sum(r.startswith('PASS Personal receipt acknowledged') for r in rows) == 1, 'acknowledgement')
        insist(sum(r.startswith('DONE ') and 'failed=0' in r for r in rows) == 1, 'exit')
        people.append(dict(owner=peer-1, processes=peer, copies=current.plans[1], state=stops[-1],
                           after=current.summary(), log=hashlib.sha256((dest/'run.log').read_bytes()).hexdigest()))
    with (case / 'Retour.json').open('x', encoding='utf8') as output:
        json.dump(dict(alone=proof, final=end, people=people), output, indent=2)
    print('PASS same two owners, levels, XP, choices, paid Forge receipts and eight items')


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('case')
    p.add_argument('--source', help='new observed duo stopped after its first paid preparation')
    p.add_argument('mode', choices=('prepare', 'alone', 'check', 'absent', 'host'))
    args = p.parse_args()
    insist(os.environ.get('SILLAGE_QA_LOCAL') == '1', 'local testing only')
    case = (CASES / args.case).resolve()
    insist(case.parent == CASES.resolve() and args.case.startswith('A01-Retour'), 'dedicated test case only')
    base = case / 'Saved/BancEssai'
    if args.mode == 'prepare':
        prepare(case, base, args.source)
    elif args.mode in ('absent', 'host'):
        insist(case.name.startswith('A01-RetourHote'), 'host test folder')
        missing_host(case, base, args.mode == 'host')
    else:
        verify(case, base, args.mode)
