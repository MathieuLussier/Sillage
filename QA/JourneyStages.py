"""Preuve sur Windows d'une aventure complète jusqu'à la limite d'une alpha."""
import argparse
import json
from JourneyBooks import pair
from JourneyControls import casts_for
from JourneyForge import replay
from JourneyProof import CASES, inspect, insist
from JourneySteps import archive, equipment, run_state, snapshots, vital_transition


def examine(case, stage):
    root = (CASES/case).resolve()
    insist(1 <= stage <= 3 and root.parent == CASES.resolve() and root.name == case, 'partial run only')
    player, = inspect(case, 1, stage, False, True, True)['people']
    session, = player['engine']['logs']
    visit, = player['visits']
    bound = session['session']
    insist(bound.get('windows') and bound['stage'] == stage and not visit['resume'] and
           not visit['noEdit'] and player['haltReads'] == stage and not player['victory']
           and len(player['parcels']) == 4*stage and len(player['paid']) == stage, 'paid Windows start')
    audit = archive(case, stage, True)
    books = snapshots(root)
    insist(not audit['missing'] and len(books) == books[-1].serial, 'write not observed')
    ledgers = root/'Saved/BancEssai'
    insist([b.digest for b in pair(ledgers)] == [b.digest for b in books[-2:]], 'unrelated save')
    rows = (ledgers/'run.log').read_text('utf-8-sig').splitlines()
    casts = casts_for(rows, books, tuple(range(1, stage+1)))
    receipts, changed = [], []
    for act in range(1, stage+1):
        halt = [b for b in books if b.act == b.cleared == act]
        bank, ready = halt[0], halt[-1]
        (prior, paid), = [(x, y) for x, y in zip(halt, halt[1:]) if x.profile[0] != y.profile[0]]
        price = prior.profile[0]-paid.profile[0]
        copy = bank.copies[act, 4].serial
        traced = player['paid'][act]
        insist((int(traced['cost']), int(traced['serial'])) == (price, copy) and
               paid.revision == prior.revision+1 and bank.inventory == prior.inventory, 'billing')
        expected = dict(prior.inventory)
        expected[copy] = replay(expected[copy], prior.revision, price)
        for b in halt:
            insist(b.inventory == (bank.inventory if b.serial < paid.serial else expected)
                   and b.credited == bank.credited and b.active and b.mastery == bank.mastery, 'deposit')
        changed.append(copy)
        ready.origin(ready.seed, 0, changed)
        proposal = ready.outfits[act]
        equipment(ready, proposal)
        insist(proposal[0] == ready.hero_talents != ready.talents and copy in proposal[3]
               and ready.lots[act][4] == 3 and copy not in ready.worn, 'premature equip')
        group = dict(receipt=run_state(bank), paid=paid.serial, price=price, copy=copy,
                     prepared=run_state(ready), proposedGear=proposal[3], proposedTree=proposal[0])
        if act < stage:
            entry = books[ready.serial]
            insist(entry.act == act+1 and entry.kit == proposal and entry.profile == ready.profile
                   and entry.signature() == ready.signature() and entry.journal == ready.journal
                   and entry.progress[:4] == ready.progress[:4], 'lost progress or charge applied twice')
            vital_transition(ready, entry)
            insist(casts[act]['tree'] == proposal[0] and copy in casts[act]['worn'], 'actual power')
            group.update(entry=run_state(entry), combat=casts[act])
        receipts.append(group)
    insist(books[-1] is ready and not ready.profile[1], 'unexpected ending')
    return dict(case=case, session=bound, seed=ready.seed, writes=len(books), affected=receipts,
                pairs=player['pairs'], clock=player['clock'], casts=casts, victory=False)


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('case')
    p.add_argument('--stage', type=int, choices=(1, 2, 3), required=True)
    a = p.parse_args()
    print(json.dumps(examine(a.case, a.stage), indent=2))
