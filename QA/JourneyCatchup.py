"""Local QA. Simulate one player with an older personal ledger at stop II.

The world, IDs and both account histories come from one real adventure.
File sets are copied intact, no hand-crafted progress or forged receipts.
"""
import argparse
import hashlib
import json
import os
import struct
import zlib

from JourneyBooks import ROOT, CASES, pair, verify_module
from JourneyDeparture import journey
from JourneyProof import insist, engine_rows, fields
from JourneyReturn import FILES, parent_halt

FINISH = CASES/'A01-RetourDepart1'

def origin(departure):
    finish = (CASES/departure).resolve()
    insist(finish.parent == CASES.resolve() and finish.name == departure and
           departure.startswith('A01-RetourDepart'), 'local, logged departure only')
    before = json.loads((finish/'Source.json').read_text('utf8'))
    return finish, parent_halt(before), finish/'Saved/BancEssai', before.get('fixture')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def reference(stale, archived=False, departure=FINISH.name):
    finish, source, end, fixture = origin(departure)
    proof = journey(finish)
    insist(json.loads(json.dumps(proof)) == json.loads((finish/'Depart.json').read_text('utf8')),
           'changed duo departure')
    if fixture:
        version = fixture['module']
        report = dict(older=stale, seed=917, owners=[], departure=departure, fixture=fixture)
        if not fixture['package']:
            verify_module(version, archived=archived)
    else:
        insist(finish == FINISH.resolve(), 'unversioned source')
        version = json.loads((ROOT/'QA/Results/2.0.0-alpha.26/Modules.json').read_text('utf8'))['Editor11']
        verify_module(version, archived=archived)
        report = dict(editor=version, older=stale, seed=917, owners=[])
    files = {}
    for peer in (1, 2):
        key = 'Peer%d' % peer
        initial = source if peer == stale else end
        _, book = pair(initial/key)
        insist((source/key/'Peer.txt').read_bytes() == (end/key/'Peer.txt').read_bytes(), 'seat mismatch')
        insist(len(book.lots) == (1 if peer == stale else 2), 'incorrect starting progress')
        report['owners'].append(book.summary())
        for leaf in FILES:
            # The authoritative snapshot is always the one after the second boss.
            parent = (end if leaf == 'Company.sav' else initial)/key
            src = parent/leaf
            if src.is_file():
                insist(src.resolve().parent == parent.resolve(), 'unexpected source')
                files[key+'/'+leaf] = src.read_bytes()
    insist(digest(files['Peer1/Company.sav']) == proof['after'], 'group save')
    report['hashes'] = {name: digest(b) for name, b in files.items()}
    return files, report, proof


def store(path, result):
    with path.open('x', encoding='utf8') as out:
        json.dump(result, out, indent=2)


def make(case, stale, departure=FINISH.name):
    insist(not case.exists(), 'preserve all existing trials')
    files, report, _ = reference(stale, departure=departure)
    for name, raw in files.items():
        leaf = case/'Saved/BancEssai'/name
        leaf.parent.mkdir(parents=True, exist_ok=True)
        with leaf.open('xb') as out:
            out.write(raw)
        insist(leaf.read_bytes() == raw, 'copy failure')
    store(case/'Avant.json', report)
    print('Stale at stop I:', stale, 'group at stop II, owners:', [x['items'] for x in report['owners']])


def validate(case, stale, *, archived=False, departure=FINISH.name):
    _, prepared, proof = reference(stale, archived=archived, departure=departure)
    _, source, end, fixture = origin(departure)
    insist(json.loads(json.dumps(prepared)) == json.loads((case/'Avant.json').read_text('utf8')), 'input mismatch')
    base = case/'Saved/BancEssai'
    data = (base/'Peer1/Company.sav').read_bytes()
    original = (end/'Peer1/Company.sav').read_bytes()
    insist(len(data) == len(original) and zlib.crc32(data[:-4]) == struct.unpack_from('<I', data, len(data)-4)[0],
           'company CRC')
    insist(data[:24] == original[:24] and data[104:112] == original[104:112]
           and data[256:256+3*61716] == original[256:256+3*61716], 'world or characters altered')
    result = dict(older=stale, group=digest(data), players=[])
    for seat in range(2):
        peer = seat+1
        name = 'Peer%d' % peer
        folder = base/name
        insist((folder/'Peer.txt').read_bytes() == (end/name/'Peer.txt').read_bytes(), 'identity')
        _, start = pair((source if peer == stale else end)/name)
        _, expected = pair(end/name)
        other, current = pair(folder)
        insist(current.serial > start.serial and current.signature() == other.signature()
               and current.profile_core == other.profile_core, 'alternating ledgers')
        insist(current.profile_core == expected.profile_core and current.inventory == expected.inventory
               and current.revision == expected.revision and current.held == expected.held
               and current.copies == expected.copies and current.outfits == expected.outfits,
               'lost or duplicate credit, lot or plan')
        insist(current.lots == {1: start.lots[1], 2: expected.lots[2]}, 'wrong prior or new receipt')
        current.origin(917, seat, (4,))
        short = (folder/'run.log').read_text('utf-8-sig').splitlines()
        rows, logs = engine_rows(case, peer, short)
        def events(prefix):
            return [fields(row) for row in rows if row.startswith(prefix+' ')]
        request, = events('JOURNEY')
        stop, = events('STOP')
        entry, = events('ENTRY')
        done, = events('DONE')
        travel, = events('TRAVEL')
        mode = dict(seed='917', peer=str(peer), normalRules='1', fast='0', resume='1', openVault='0',
                    noEdit='1')
        if fixture:
            visit, = logs['logs']
            session = visit['session']
            insist(session['module'] == fixture['module'] and session['stage'] == fixture['stage'] and
                   session.get('windows') == fixture['package'] and session['players'] == 2, 'mixed versions')
            mode.update(visit=str(session['visit']), explore='0', delay='0')
        insist(request == mode, 'wrong mode')
        insist(stop == proof['players'][seat]['halt'] and entry['act'] == '2' and entry['seat'] == str(seat)
               and entry['seed'] == '917' and entry['tree'] == '2' and
               all(entry[k] == stop[k] for k in ('level', 'xp', 'need', 'choices', 't')), 'stale group')
        insist(done['failed'] == '0' and travel['completed'] == travel['stopCount'] == '1' and
               not any(x.startswith(('FAIL ', 'INTERRUPTED ', 'OFFER ', 'REST ', 'OUTFIT ', 'PAID ',
                                     'PASS Single ending')) for x in rows), 'spurious progress or error')
        for prefix in ('PASS Every receipt', 'PASS No time, healing', 'PASS Personal receipt acknowledged',
                       'PASS Saved at the preview boundary'):
            insist(sum(x.startswith(prefix) for x in rows) == 1, prefix)
        parcels = [(int(r['act']), int(r['site']), int(r['owner']), int(r['serial']), int(r['model']))
                   for r in events('PARCEL')]
        insist(parcels == [(a, s, seat, item.serial, item.model) for (a, s), item in sorted(expected.copies.items())],
               'inventory displayed for wrong seat')
        result['players'].append(dict(seat=seat, stop=stop, initial=start.summary(), restored=current.summary(),
                                      items=parcels, engine=logs))
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=('prepare', 'check', 'audit'))
    parser.add_argument('case')
    parser.add_argument('peer', type=int, choices=(1, 2))
    parser.add_argument('--departure', default=FINISH.name)
    args = parser.parse_args()
    path = (CASES/args.case).resolve()
    insist(os.environ.get('SILLAGE_QA_LOCAL') == '1' and path.parent == CASES.resolve()
           and args.case.startswith('A01-Rattrapage'), 'local campaign QA only')
    if args.action == 'prepare':
        make(path, args.peer, args.departure)
    else:
        evidence = validate(path, args.peer, archived=args.action=='audit', departure=args.departure)
        if args.action == 'check':
            store(path/'Apres.json', evidence)
        else:
            insist(json.loads(json.dumps(evidence)) == json.loads((path/'Apres.json').read_text('utf8')),
                   'changed evidence')
        print('PASS restored receipt for peer', args.peer, 'and unchanged second receipt for peer', 3-args.peer)
