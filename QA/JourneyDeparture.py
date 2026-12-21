"""Paid duo checkpoint through a joint departure. Isolated paid duo or historical Editor11 fixture.

Reopening this checkpoint cannot establish a fresh run or a complete adventure.
Verify actual stored equipment after combat against each owner's original plan.
"""
import hashlib
import json
import os
import struct
import sys
import zlib

from JourneyBooks import CASES, draw, owner_state, pair
from JourneyProof import engine_rows, fields, insist, progression
from JourneyReturn import SOURCE, checkpoint, parent_halt, stop_fields
from JourneySteps import equipment


def active(data, seat):
    at = 256 + (seat+1)*61716
    def word(fmt, offset):
        return struct.unpack_from('<'+fmt, data, at+offset)
    return (word('I', 56196)[0], word('8H', 56472), word('36HI', 59296), word('6I', 59448+180))


def state(data, seat):
    at = 256 + (seat+1)*61716
    return (struct.unpack_from('<i', data, at+48)[0], data[at+80:at+84].hex(),
            data[at+84:at+88].hex(), struct.unpack_from('<H', data, at+59448+344)[0])


def source_data(before=None):
    original = parent_halt(before) if before else SOURCE
    first = original/'Peer1/Company.sav'
    fixture = before.get('fixture') if before else None
    source = checkpoint(first, 3, fixture)
    raw = first.read_bytes()
    key = bytes.fromhex(source['session'])
    records = []
    for seat in range(2):
        _, book = pair(original/('Peer%d' % (seat+1)))
        goods, history, purse = owner_state(raw, seat, 917, key, settled=1)
        if not fixture:
            insist(len(history) == 8 and purse == (164, 0, 0, 0), 'initial rewards')
            insist(book.lots[1] == (key, seat, 164, 620, 3), 'initial receipt')
        insist({k: c.kind for k, c in book.copies.items()} == {k: v for k, v in goods.items() if v[0]},
               'initial items')
        book.origin(917, seat, (4,))
        before = active(raw, seat)
        plan = book.outfits[1]
        insist(not before[0] and not any(before[3]) and plan[0] == 2 and 4 in plan[3], 'initial plan')
        equipment(book, plan)
        records.append((book, history))
    insist(records[0][0].outfits[1] != records[1][0].outfits[1], 'equal equipment')
    return source, raw, records


def journey(case):
    expected = json.loads((case/'Source.json').read_text('utf8'))
    before, initial, owners = source_data(expected)
    original = parent_halt(expected)
    fixture = expected.get('fixture')
    stage = fixture['stage'] if fixture else 3
    insist(before['sha256'] == expected['sha256'], 'old checkpoint changed')
    key = initial[8:24]
    base = case/'Saved/BancEssai'
    result = dict(seed=917, checkpoint=before['sha256'], players=[])
    data = (base/'Peer1/Company.sav').read_bytes()
    insist(len(data) == 309404 and data[:24] == initial[:24], 'changed game or format')
    insist(zlib.crc32(data[:-4]) == struct.unpack_from('<I', data, len(data)-4)[0], 'checkpoint incomplete')
    insist(struct.unpack_from('<ii', data, 104) == (3, 0), 'still a duo and not finished')
    result['after'] = hashlib.sha256(data).hexdigest()
    clock = struct.unpack_from('<ii', data, 256+24)
    for seat, (previous, history) in enumerate(owners):
        peer = seat+1
        name = 'Peer%d' % peer
        folder = base/name
        insist((folder/'Peer.txt').read_bytes() == (original/name/'Peer.txt').read_bytes(), 'identity')
        insist(expected['owners'][seat]['sha256'] == previous.digest, 'modified source ledger')
        local = (folder/'run.log').read_text('utf-8-sig').splitlines()
        full, origins = engine_rows(case, peer, local)
        def events(prefix):
            return [fields(row) for row in full if row.startswith(prefix)]
        opened, = events('JOURNEY ')
        mode = dict(seed='917', peer=str(peer), normalRules='1', fast='0', resume='1', openVault='0', noEdit='1')
        if fixture:
            visit, = origins['logs']
            session = visit['session']
            insist(session['module'] == fixture['module'] and session['stage'] == stage and
                   session.get('windows') == fixture['package'], 'wrong module at departure')
            mode.update(visit=str(session['visit']), explore='0', delay='0')
        insist(opened == mode, 'resumed case only')
        insist(not any(x.startswith(('FAIL ', 'INTERRUPTED ', 'PAID ', 'OUTFIT ', 'PASS Single ending',
                                    'PASS Confirmed exactly one Forge')) for x in full), 'repeat or premature end')
        for prefix, required in [('PASS Every receipt', 2), ('PASS Personal receipt acknowledged', 1),
                                 ('PASS No time, healing', 2), ('PASS Valid confirmed plan', 2),
                                 ('PASS Real copies, trait rolls', 1), ('PASS Same hero, exact XP', 1),
                                 ('PASS Saved at the preview boundary', 1)]:
            insist(sum(x.startswith(prefix) for x in full) == required, prefix)
        entry, arrival = events('ENTRY ')
        first, second = events('STOP ')
        prior = stop_fields(expected, original/name, peer)
        insist(prior == first and second['act'] == '2', 'first or second stop')
        for act, e in enumerate((entry, arrival), 1):
            insist((e['seat'], e['peer'], e['act'], e['seed']) == (str(seat), str(peer), str(act), '917'),
                   'wrong actor')
            insist((int(e['region']), int(e['guardian'])) == draw(917, act, stage)[:2], 'draw')
            insist(e['t'] == first['t'] and progression(e) == progression(first) == state(initial, seat),
                   'lost progression')
        insist(entry['tree'] == '0' and arrival['tree'] == '2', 'new talent')
        depart, = events('REST ')
        insist(depart['act'] == '1' and events('OFFER ') and all(d['act'] == '2' for d in events('OFFER ')),
               'one departure and new offers only')
        finished, = events('TRAVEL ')
        done, = events('DONE ')
        insist(finished['stopCount'] == '2' and finished['completed'] == '1' and done['failed'] == '0', 'exit')
        alternate, posted = pair(folder)
        insist(alternate.signature() == posted.signature() and alternate.profile_core == posted.profile_core,
               'second halt not stored in both alternating ledgers')
        insist(posted.outfits[1] == previous.outfits[1] and all(posted.copies[k] == item
               for k, item in previous.copies.items()), 'changed proposal or lot')
        insist(len(posted.lots) == 2, 'wrong number of receipts')
        insist(all(posted.inventory[k] == v for k, v in previous.inventory.items()), 'modified paid item')
        insist(len(posted.inventory) == len(posted.copies) == 8 and not posted.held, 'second inventory')
        posted.origin(917, seat, (4,))
        goods, choices, purse = owner_state(data, seat, 917, key, settled=2)
        insist({k: c.kind for k, c in posted.copies.items()} == {k: v for k, v in goods.items() if v[0]},
               'host and account loot')
        parcels = [(int(p['act']), int(p['site']), int(p['serial']), int(p['model']), int(p['owner']))
                   for p in events('PARCEL ')]
        expected_parcels = [(a, s, v.serial, v.model, seat) for (a, s), v in sorted(posted.copies.items())]
        insist(parcels == expected_parcels[:4] + expected_parcels, 'printed receipts')
        split = len(history)
        expected_size = int(second['choices']) if fixture else 16
        insist(choices[:split] == history and len(choices) == expected_size > split and
               all(row[-1]>>4 == 2 for row in choices[split:]),'personal journal')
        insist([(int(o['token']), int(o['id']), int(o['group'])) for o in events('OFFER ')] ==
               [((1 << 20)+row[0], row[1], peer) for row in choices[split:]], 'offer and journal mismatch')
        # Party::CreditParty keeps the cumulative credit watermark on the
        # latest receipt even between deposits. The campaign purse, in
        # contrast, is frozen at each victory. In this replay the last
        # tick grants 15 for the kill and 24 for the objective.
        kills, bosses = struct.unpack_from('<ii', data, 256+32)
        pilot, = struct.unpack_from('<i', data, 256+(seat+1)*61716+8)
        insist(kills == int(events('PATH ')[-1]['kills']) == posted.profile[2] == posted.mastery[pilot]
               and sum(posted.mastery) == kills and bosses == posted.profile[3] == 2, 'group mastery')
        insist(purse[0] == previous.lots[1][2] and posted.lots[1] == (key, seat, purse[1]-15-24, kills-1, 3)
               and posted.lots[2] == (key, seat, purse[1], kills, 0), 'credit watermark or boss reward')
        insist(progression(second) == state(data, seat) and second['t'] == '%d:%d' % clock, 'second state')
        insist(int(second['balance']) == posted.profile[0] == purse[1]-120 == previous.profile[0]+int(second['shards'])
               and posted.profile[1] == 0 and not any(purse[2:]), 'double credit or debit')
        applied = active(data, seat)
        insist(applied == previous.outfits[1], 'confirmed outfit missing after combat')
        equipment(posted, applied)
        result['players'].append(dict(seat=seat, initial=first, arrival=arrival, halt=second, outfit=applied,
                                      model=posted.inventory[4].model, history=len(choices), ledger=posted.summary(),
                                      purse=purse, watermark=[posted.lots[n][2:] for n in (1, 2)], hero=pilot,
                                      timings=events('TIMES '), engine=origins))
    a, b = result['players']
    insist(progression(a['halt']) == progression(b['halt']), 'different common XP')
    return result


if __name__ == '__main__':
    insist(os.environ.get('SILLAGE_QA_LOCAL') == '1', 'local QA only')
    if sys.argv[1:] == ['--source']:
        source, _, books = source_data()
        print('PASS two original paid owners', [(b.inventory[4].model, len(hist)) for b, hist in books])
    else:
        name, = sys.argv[1:]
        directory = (CASES/name).resolve()
        insist(directory.parent == CASES.resolve() and name.startswith('A01-RetourDepart'), 'isolated copy only')
        report = journey(directory)
        with (directory/'Depart.json').open('x', encoding='utf8') as output:
            json.dump(report, output, indent=2)
        print('PASS single departure, two original Forge purchases applied, two durable lots each')
