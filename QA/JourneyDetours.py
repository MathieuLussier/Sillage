"""Check ordinary solo itineraries with optional sites and reserve items.

Read only pre-existing ledgers, atomic observer copies and original logs.
The level-up and bonus-card histories and both post-victory slots must agree
even after the sixteenth item, with no extra credit for a reserved item.
"""
import argparse
import json
from ChapterSeeds import draw
from JourneyProof import CASES, engine_rows, fields, inspect, insist
from JourneyBooks import expedition_drop, pair
from JourneySteps import snapshots, equipment, run_state


def examine(name, normal):
    case = (CASES/name).resolve()
    proof = inspect(name, 1, 4, True, normal, True)['people'][0]
    manifest = proof['engine']['logs'][0]['session']
    scope = manifest['explore']
    insist(scope in (1, 2) and not proof['paid'] and proof['visits'][0]['noEdit'], 'wrong course')
    stage = manifest['stage']
    seed = int(proof['seed'])
    places = [1, 2, 3, 4, 5, 7] if scope == 1 else list(range(1, 9))
    original = case/'AvantCoffre'
    trail = snapshots(case)
    before, final = pair(original)
    alternate, restart = pair(case/'Saved/BancEssai')
    insist([b.serial for b in trail] == list(range(1, final.serial+1)), 'missed a write')
    insist(before.digest == trail[-2].digest and final.digest == trail[-1].digest == alternate.digest,
           'different final ledger')
    insist(not final.active and final.profile[1::2] == (1, 4) and restart.active and restart.act == 1 and
           restart.game != final.game and restart.level == 1 and restart.earned == 0 and not any(restart.purse)
           and final.signature() == restart.signature() and final.profile_core == restart.profile_core,
           'replay or lost permanent state')
    lines, _ = engine_rows(case, 1, (original/'run.log').read_text('utf-8-sig').splitlines(), first=True)
    visits = [fields(s) for s in lines if s.startswith('VISIT ')]
    insist(len(visits) == 4, 'missing visit')
    for book in trail + [restart]:
        count = len(places) * (book.cleared if book is not restart else 4)
        insist(len(book.copies) == count and book.capacity == 16 and
               set(book.inventory) == set(range(1, min(16, count)+1)) and
               book.held == set(range(17, count+1)) and not any(book.worn), 'lost, converted or equipped item')
        book.origin(seed, 0)
        if book is restart:
            continue
        insist(book.kit == trail[0].kit, 'outfit changed without confirmation')
        equipment(book, book.kit)
        insist([book.region, book.guardian] == list(draw(seed, book.act, stage)[:2]), 'changed draw')
    budgets, deposited = 0, []
    for act, visit in enumerate(visits, 1):
        _, _, plan = draw(seed, act, stage)
        mask = sum(1 << site for site in places)
        insist(int(visit['act']) == act and int(visit['scope']) == scope and
               int(visit['sites']) & mask == mask and int(visit['secured']) == mask, 'missing personal parcel')
        if scope == 2:
            insist(int(visit['events']) == 3 + (plan//2) % 3 and int(visit['chamber']) == 1 and
                   int(visit['supplies']) == 2 + (plan//4) % 3, 'partial exploration')
        bank = next(b for b in trail if b.cleared == act)
        prior = trail[bank.serial-2]
        insist(not prior.cleared == act and bank.active and bank.earned > budgets and
               bank.profile[0] == bank.purse[act-1] and bank.credited == (bank.kills, bank.profile[0]),
               'premature ending, lost choices or duplicate earnings')
        budgets = bank.earned
        for step, site in enumerate(places):
            item = bank.copies[act, site]
            insist(item.serial == (act-1)*len(places)+step+1 and
                   item.kind == expedition_drop(seed, act, 0, site, plan) == bank.spoils[act, site],
                   'wrong treasure or order at %d/%d' % (act, site))
        if act != 4:
            entry = next(b for b in trail if b.act == act+1)
            insist(entry.level == bank.level and entry.xp == bank.xp and entry.clock == bank.clock and
                   entry.alive == bank.alive and entry.journal == bank.journal and entry.kit == bank.kit and
                   entry.cooldowns == bank.cooldowns and entry.signature() == bank.signature(), 'first instant')
        deposited.append(dict(visit=visit, record=run_state(bank), ids=[bank.copies[act, s].serial for s in places],
                              held=sorted(bank.held)))
    insist([(a, i, c.serial, c.model) for (a, i), c in sorted(final.copies.items())] == proof['parcels'],
           'observer vs individual receipts')
    maxed, after = set(), []
    for level, power, rank, kind, source in final.journal:
        if kind != 0:
            continue
        if len(maxed) >= 2:
            after.append([source >> 4, level, power, rank])
        if rank == 3:
            maxed.add(power)
    insist(len(maxed) >= 2 and any(item[0] == 4 for item in after), 'no late selections after two caps')
    insist(final.profile[0] == final.purse[3] + 5 * final.goals.bit_count(), 'currency conversion')
    return dict(case=name, manifest=manifest, actualTime=not proof['visits'][0]['fast'], clocks=proof['clock'],
                halts=proof['rests'], saves=len(trail), deposits=deposited, maxed=sorted(maxed),
                laterRanks=after, victory=final.summary(), newGame=restart.summary())


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('case')
    parser.add_argument('--normal-speed', action='store_true')
    args = parser.parse_args()
    print(json.dumps(examine(args.case, args.normal_speed), indent=2))
