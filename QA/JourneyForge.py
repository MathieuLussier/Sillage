"""Forensic checks on Forge transactions in disposable v29 ledgers.

A successful random operation can leave the value unchanged. Verify the
roll *after* it was paid, and count a changed trait only when the two
inscriptions differ. The seed fixture selects only free trait cells.
"""
import argparse
from dataclasses import replace
import json
from ChapterSeeds import matrix, route, scramble
from JourneyBooks import CASES, direct_drop, insist, pair, slot_of, traits
from JourneySteps import snapshots, equipment

EDGES = (4, 8, 13, 19, 26, 33)


def quality(packed):
    q = 4 if packed & 0x8000 else (packed >> 4) & 3
    return q, 2 if q == 4 else q


def free_slots(seed):
    selection = []
    for act in range(1, 4):
        piece, ident = direct_drop(seed, act, 0, 4)
        q, limit = quality(piece)
        initial = traits(piece, ident, seed, act, 0, 4, act*4)
        selection.append(dict(act=act, model=ident, position=slot_of(ident), quality=q,
                              free=limit*2-sum(v != 0 for v in initial)))
    return selection


def fixture():
    # Reuse the first suitable existing map witness. No simulation of
    # difficulty, player choices, or resulting Forge values.
    seen = 0
    for seed in sorted({w[-1] for w in matrix()['plans']}):
        sample = free_slots(seed)
        seen += 1
        if len({x['position'] for x in sample}) == 3 and all(x['free'] > 0 for x in sample):
            return dict(seed=seed, considered=seen, eligibility=sample, variant=route(seed))
    raise ValueError('no existing fixture with three different positions and open lines')


def paid_routes():
    """Direct four-act witnesses picked solely for their draw and editable drops.

    These are initial conditions, never a claim of victory, affordability
    or even that the requested plan did not need a fallback in the engine.
    """
    cases = []
    for stage, column, seed in ((8,2,381),(12,1,68381),(12,2,15744),(12,3,62334)):
        path = route(seed, stage)
        slots = free_slots(seed)
        insist(len(path) == 4 and all(row[:2] == (column,column) for row in path),
               'different district or guardian')
        insist(all(piece['free']>0 for piece in slots) and len({piece['position'] for piece in slots})==3,
               'expected three new slots and a free line on each item')
        cases.append(dict(stage=stage, column=column, seed=seed, route=path, pieces=slots))
    return cases


def replay(item, revision, price):
    q, capacity = quality(item.piece)
    insist(not item.lock and not item.chosen and not item.flags, 'expected a fresh item')
    state = item.serial*31337 + revision
    def pick(n):
        nonlocal state
        state = scramble(state+0x9e3779b9)
        return state % n
    def value(band):
        return EDGES[band] + pick(EDGES[band+1]-EDGES[band])
    lines = list(item.lines)
    if price == 95:
        for i, v in enumerate(lines):
            if not v:
                continue
            band = sum((v & 255) >= bound for bound in EDGES[1:5])
            lines[i] = (v & 0xff00) | value(band)
    elif price == 65:
        used = [i for i in range(6) if i%3 < capacity and lines[i]]
        insist(used, 'no editable line')
        lines[used[pick(len(used))]] = 0
    elif price == 120:
        free = [i for i in range(6) if i%3 < capacity and not lines[i]]
        insist(free, 'no free line')
        target = free[pick(len(free))]
        slot = slot_of(item.model)
        known = {(v>>8)-1 for v in lines if v}
        codes = [c for c in range(120) if (c%10 >= 5)==(target >= 3) and c not in known
                 and (slot not in (1, 2, 3) or (c//10+slot)%4)]
        code = codes[pick(len(codes))]
        roll = pick(100) + 2*q
        lines[target] = ((code+1)<<8) | value(sum(roll >= edge for edge in (35, 68, 90, 102)))
    else:
        raise ValueError('only additions, erasures and value rerolls in this experiment')
    return replace(item, lines=tuple(lines))


def settle(books, receipts, fresh):
    # A first adventure on a clean account. At the fourth guardian, the
    # deposit and the one-time profile goals are two successive commits.
    first, last = books[0], books[-1]
    insist(first.profile == (0, 0, 0, 0) and not first.goals and not any(first.mastery), 'nonempty profile')
    deposits, charges = [], 0
    for n in range(1, 5):
        bank = next(b for b in books if b.cleared == n)
        amount = bank.purse[n-1]
        gain = amount - (bank.purse[n-2] if n > 1 else 0)
        insist(bank.kills == bank.mastery[bank.hero] and sum(bank.mastery) == bank.kills and
               bank.credited == (bank.kills, amount), 'unpaid or repeated mastery')
        insist(not bank.goals and bank.profile == (amount-charges, 0, 0, 0) and bank.active == 1 and
               bank.bosses == n and not bank.reward and bank.copies[n, 4].serial == 4*n, 'early settlement')
        deposits.append(dict(act=n, serial=bank.serial, total=amount, net=gain, charges=charges,
                             balance=bank.profile[0], mastery=bank.kills, guardian=bank.copies[n,4].serial))
        if n < 4:
            charges += receipts[n-1]['price']
    previous = books[-2]
    goals = (last.goals & ~previous.goals).bit_count()
    insist(previous.serial+1 == last.serial and previous.signature() == last.signature()
           and previous.credited == last.credited and previous.mastery == last.mastery
           and last.profile == (previous.profile[0]+5*goals, 1, last.kills, 4)
           and last.profile_casts == last.casts and not last.active, 'wrong final award')
    if fresh is not None:
        insist(fresh.profile_core == last.profile_core and not fresh.kills and not fresh.bosses
               and not fresh.casts and not fresh.reward and not any(fresh.perks) and not fresh.journal
               and not any(fresh.purse) and not any(fresh.credited), 'profile or run reset')
    return dict(deposits=deposits, paid=charges, awarded=goals*5, goals=goals,
                balance=last.profile[0], casts=last.casts, kills=last.kills)


def examine(case):
    directory = (CASES/case).resolve()
    insist(directory.parent == CASES.resolve() and case.startswith(('A01-Preparation', 'A01-Achats')) and directory.name == case, 'isolated trial only')
    books = snapshots(directory)
    last = books[-1]
    missing = sorted(set(range(1, last.serial+1)) - {b.serial for b in books})
    verified, changed = [], []
    for act in range(1, 4):
        stop = [x for x in books if x.act == x.cleared == act]
        ready = stop[-1]
        entry = next(x for x in books if x.act == act+1)
        serial = stop[0].copies[act, 4].serial
        before, after = next((b,c) for b,c in zip(stop,stop[1:]) if b.profile[0] != c.profile[0])
        price = before.profile[0] - after.profile[0]
        insist(before.serial+1 == after.serial and after.revision == before.revision+1, 'missing paid write')
        insist(ready.serial+1 == entry.serial and entry.kit == ready.outfits[act], 'missing commitment')
        item = before.inventory[serial]
        insist(item == before.copies[act,4] and serial in entry.worn, 'wrong boss piece')
        desired = replay(item, before.revision, price)
        expected = dict(before.inventory)
        expected[serial] = desired
        insist(expected == after.inventory == ready.inventory == entry.inventory, 'unexpected transaction')
        insist(stop[0].profile[0] == before.profile[0] and all(b.profile[0] == after.profile[0]
               for b in stop if b.serial >= after.serial), 'extra charge')
        insist(entry.journal == ready.journal and ready.cooldowns == entry.cooldowns and
               ready.progress[:4] == entry.progress[:4] and ready.talents != entry.talents, 'stale or reset hero')
        equipment(entry, entry.kit)
        if item != desired:
            changed.append(serial)
        verified.append(dict(act=act, serial=serial, price=price, before=before.serial, paid=after.serial,
                             debitRevision=before.revision, prior=item.lines, applied=desired.lines,
                             changed=item!=desired, tree=entry.talents, arrival=entry.serial))
    last.origin(last.seed, 0, changed)
    cold = (directory/'AvantCoffre').is_dir()
    game = new = None
    if cold:
        _, closed = pair(directory/'AvantCoffre')
        alternate, new = pair(directory/'Saved/BancEssai')
        insist(last.digest == closed.digest == alternate.digest, 'different history on cold load')
        insist(last.signature() == new.signature() and last.profile == new.profile and
               last.game != new.game and new.active and not new.earned and new.level == new.act == 1
               and not new.cleared and last.kit == new.kit, 'permanent or temporary state')
        game = new.summary()
    insist(last.profile[1] == 1 and len(last.copies)==16, 'final receipt')
    return dict(seed=last.seed, observed=len(books), missing=missing, receipts=verified,
                changes=len(changed), final=last.summary(), fresh=game,
                settlement=settle(books, verified, new))


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('case', nargs='?')
    cli.add_argument('--routes',action='store_true',help='show conditions only, no game results')
    arg = cli.parse_args()
    insist(not(arg.routes and arg.case),'separate a route prediction from an observed ledger')
    print(json.dumps(paid_routes() if arg.routes else examine(arg.case) if arg.case else fixture(), indent=2))
