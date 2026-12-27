"""Check an isolated Windows duo suspended at stop II, then brought through IV.

Run with --archive once when both processes have exited after the second
receipt. Run without it after the resumed game and the cold Vault visit.
"""
import argparse
import hashlib
import json
import struct
import zlib
from ChapterSeeds import draw
from JourneyBooks import ROOT, CASES, journey, owner_state, pair
from JourneyDeparture import state
from JourneyProof import fields, inspect, insist, progression

FILES = ('A.sav', 'B.sav', 'Talents.sav', 'Interface.sav', 'Company.sav', 'run.log')


def snapshot(case, home):
    source = case / 'Saved/BancEssai'
    insist(not home.exists() and source.resolve().parents[1] == case, 'new evidence folder only')
    for peer in ('Peer1', 'Peer2'):
        where = source / peer
        insist(where.resolve().parent == source.resolve(), 'unexpected peer folder')
        dest = home / peer
        dest.mkdir(parents=True, exist_ok=False)
        for leaf in FILES:
            origin = where / leaf
            if not origin.exists() and leaf not in ('A.sav', 'B.sav', 'run.log'):
                continue
            insist(origin.resolve().parent == where.resolve(), 'unexpected ledger path')
            with (dest / leaf).open('xb') as output:
                output.write(origin.read_bytes())
            insist((dest / leaf).read_bytes() == origin.read_bytes(), 'snapshot mismatch')


def check_prior(book, closed, purse):
    # CreditParty keeps cumulative kill and coin high-water marks in the
    # most recent receipt until the next deposit. Its contents never change.
    insist(book.lots[1] == closed.lots[1], 'earlier sealed lot')
    for before, after in ((book.copies, closed.copies), (book.inventory, closed.inventory)):
        insist(all(after[k] == v for k, v in before.items()), 'altered prior deposit')
    old, updated = book.lots[2], closed.lots[2]
    insist(old[:2] == updated[:2] and old[4:] == updated[4:], 'changed receipt')
    insist(old[2:4] == book.profile[0:3:2] and old[2] == purse[1], 'wrong halt credit')
    for slot in (2, 3):
        values = [closed.lots[k][slot] for k in range(1, 5)]
        insist(values[0] <= old[slot] <= values[1] <= values[2] <= values[3],
               'regressing or duplicate credit')
    for act, total in enumerate(purse, 1):
        insist(total <= closed.lots[act][2] <= purse[min(act, 3)], 'credit outside act')
    insist(closed.lots[4][2:4] == closed.profile[0:3:2] and purse[3] == closed.profile[0],
           'wrong final credit')
    return dict(atHalt=old[2:4], beforeNext=updated[2:4], final=closed.lots[4][2:4])


def observe(name, archive=False):
    case = (CASES / name).resolve()
    insist(case.parent == CASES.resolve() and name == case.name and name.startswith('A01-'), 'isolated journey')
    home = case / 'HalteII'
    people = inspect(name, 2, 2 if archive else 4, not archive, True, True)['people']
    logs = people[0]['engine']['logs']
    session = logs[0]['session']
    stage = session['stage']
    insist('windows' in session and stage >= 4 and len(logs) == (1 if archive else 3), 'Windows sessions')
    insist(all(all(v['noEdit'] for v in p['visits']) and not p['changes'] for p in people), 'unchanged gear')
    if archive:
        snapshot(case, home)
    insist(home.resolve().parent == case, 'checkpoint outside case')
    raw = (home / 'Peer1/Company.sav').read_bytes()
    insist(len(raw) == 309404 and struct.unpack_from('<II', raw) == (0x53475631, 2014)
           and zlib.crc32(raw[:-4]) == struct.unpack_from('<I', raw, len(raw)-4)[0]
           and struct.unpack_from('<ii', raw, 104) == (3, 0), 'two seats, unclosed checkpoint')
    key = raw[8:24]
    result = dict(case=name, package=session['windows'], stage=stage, adventure=key.hex(),
                  company=hashlib.sha256(raw).hexdigest(), people=[])
    if not archive:
        terminal = journey(name, 2, True)
        insist(terminal['adventure'] == key.hex(), 'different finished game')
        group = (case / 'AvantCoffre/Peer1/Company.sav').read_bytes()
        result['closed'] = terminal
    for peer, who in enumerate(people, 1):
        seat, seed = who['seat'], int(who['seed'])
        folder = home / ('Peer%d' % peer)
        _, book = pair(folder)
        record = folder / 'run.log'
        first = who['engine']['logs'][0]
        rows = record.read_text('utf-8-sig').splitlines()
        reference = (ROOT / first['file']).read_bytes()
        insist(seat == peer-1 and hashlib.sha256(reference).hexdigest() == first['sha256']
               and rows == reference.decode('utf-8-sig').splitlines(), 'seat or first transcript')
        stop, = [fields(s) for s in rows if s.startswith('STOP act=2 ')]
        point = progression(stop)
        insist(state(raw, seat) == point and tuple(map(int, stop['t'].split(':'))) ==
               struct.unpack_from('<ii', raw, 256+24), 'paused XP, level, choices or clock')
        ref = 256 + 61716*(seat+1) + 59448
        insist(tuple(raw[ref+18:ref+20]) == draw(seed, 2, stage)[:2], 'changed draw')
        goods, journal, purse = owner_state(raw, seat, seed, key, settled=2)
        insist(len(journal) == point[3] and purse[1] == int(stop['balance']) == book.profile[0],
               'halt history or balance')
        book.origin(seed, seat)
        insist(len(book.copies) == len(book.inventory) == 8 and len(book.lots) == 2
               and all(b[:2] == (key,seat) for b in book.lots.values())
               and {k:c.kind for k,c in book.copies.items()} == {k:v for k,v in goods.items() if v[0]},
               'mismatched receipt identities')
        evidence = dict(peer=peer, halt=stop, xpBits=point[1:3], book=book.summary(),
                        choices=journal, bosses=[book.copies[a,4].serial for a in (1,2)])
        if not archive:
            later = (case / 'Saved/BancEssai' / folder.name / 'run.log').read_text('utf-8-sig').splitlines()
            resumed = later[len(rows):]
            entries = [fields(s) for s in resumed if s.startswith('ENTRY ')]
            insist([int(e['act']) for e in entries] == [2,3,4] and who['returns'] == 1 and
                   who['haltReads'] == 4 and who['victory'] == 1, 'halt must be re-opened exactly once')
            insist(all(progression(e) == point and e['t'] == stop['t'] for e in entries[:2]),
                   'recovered progression or first frame of III')
            _, closed = pair(case / 'AvantCoffre' / folder.name)
            _, final_journal, totals = owner_state(group, seat, seed, key)
            insist(final_journal[:len(journal)] == journal, 'lost or altered power history')
            evidence['credit'] = check_prior(book, closed, totals)
            evidence.update(restored=entries[0], nextMap=entries[1], finalMap=entries[2],
                            finalChoices=len(final_journal))
        result['people'].append(evidence)
    return result


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('case')
    cli.add_argument('--archive', action='store_true')
    args = cli.parse_args()
    print(json.dumps(observe(args.case, args.archive), indent=2))
