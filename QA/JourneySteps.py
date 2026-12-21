"""Cross-check a sequence of unmodified v29 solo QA snapshots at each halt.

Use the same tested copies for recovery experiments. Refuse to infer a
before/after transition when the observer missed either durable record.
"""
import argparse
import json
import struct
from JourneyBooks import Book, CASES, draw, insist, pair, slot_of
from JourneyProof import account
from JourneyRecovery import STOPS


def run_state(b):
    return dict(serial=b.serial, time=b.clock, level=b.level, xp=b.xp, choices=b.earned,
                hero=b.hero, act=b.act, paid=b.cleared, active=b.active, health=b.alive,
                timers=b.cooldowns, talents=b.talents, profileTree=b.hero_talents,
                equipped=b.worn, balance=b.profile[0], revision=b.revision, sha256=b.digest)


def equipment(b, kit):
    tree, gear, marks, serials = kit
    insist(marks[-1] == 1 and not any(gear[:2]), 'unexpected legacy layout')
    for slot, serial in enumerate(serials):
        item = b.inventory.get(serial)
        if serial:
            insist(item and slot_of(item.model) == slot and item.piece == gear[2+slot], 'slot or piece')
            insist(item.lines == marks[slot*6:slot*6+6], 'equipped inscription')
        else:
            insist(not gear[2+slot] and not any(marks[slot*6:slot*6+6]), 'inherited old bonus')


def vital_transition(ready, entry):
    # The single-point test path uses only the three original root nodes.
    # The shield cap depends on the preserved card, never on this outfit.
    insist(ready.talents in (0, 1, 2, 4) and entry.talents in (1, 2, 4), 'unexpected school in root test')
    hp, maximum, shield = ready.alive
    maximum += 12 * (int(entry.talents == 2) - int(ready.talents == 2))
    insist(entry.alive == (min(hp, maximum), maximum, shield), 'free heal, shield or stale maximum')
    insist(entry.casts == ready.casts and entry.cooldowns == ready.cooldowns, 'free cast at crossing')


def power_series(case):
    """Measure casts at the end of their first real tick in the known H3 fixture."""
    root = (CASES / case).resolve()
    insist(root.parent == CASES.resolve() and case == 'A01-Preparation25', 'dedicated fixture')
    books = snapshots(root)
    samples, boundaries = [], []
    def f32(value):
        return struct.unpack('<f', struct.pack('<f', value))[0]
    for i, b in enumerate(books):
        if i and books[i-1].act != b.act:
            prior = books[i-1]
            insist(prior.serial+1 == b.serial and prior.cleared == b.act-1 and b.kit == prior.outfits[prior.act],
                   'missing first instant')
            insist(prior.journal == b.journal and prior.progress[:4] == b.progress[:4], 'power progress')
            vital_transition(prior, b)
            boundaries.append(dict(step=b.clock, previous=prior.serial, current=b.serial,
                                   healthBefore=prior.alive, healthAfter=b.alive, timers=b.cooldowns))
        # Pas astral lasts 27 ticks. The game assigns its full delay in
        # beginPower then advancePower consumes one tick on the same step.
        # Never count a repeated halt record as a cast.
        if b.act == b.cleared or b.power_ticks != 26:
            continue
        insist(b.hero == 3 and b.seed == 25 and b.casts > 0 and sum(b.battle) > 0, 'expected real cast')
        insist(not b.sigils and b.charm != 3 and not b.passives[12] and not b.perks[56]
               and not any(b.perks[25:35]) and b.gear[1] == 0 and sum((x & 15) == 3 for x in b.gear[2:]) < 2,
               'unexpected delay modifier')
        insist(b.talents == (0, 2, 4, 1)[b.act-1], 'unexpected talent')
        equipment(b, b.kit)
        pct = (b.gear[-1] & 0x7fff) >> 6
        insist((b.worn[5], pct) == ((0, 0) if b.act == 1 else (4, 10)), 'amulet change')
        equipped = f32(5 * f32(1 - f32(f32(.01) * pct)))
        predicted = f32(equipped * f32(.92)) if b.talents == 4 else equipped
        insist(b.power_cd == predicted, 'cooldown differs from the actual gear and talent')
        samples.append(dict(act=b.act, serial=b.serial, cast=b.casts, step=b.clock, tree=b.talents,
                            amulet=b.worn[5], reduction=pct, measured=b.power_cd, expected=predicted,
                            counts=b.battle, sha256=b.digest))
    insist(len(boundaries) == 3 and {s['act'] for s in samples} == {1, 2, 3, 4}, 'insufficient casts')
    insist(all(x['cast'] < y['cast'] for x, y in zip(samples, samples[1:])), 'reused cast')
    return dict(case=case, boundaries=boundaries, casts=samples)


def prefix(prev, cur):
    insist(cur.game == prev.game and cur.seed == prev.seed and cur.hero == prev.hero, 'identity')
    insist(cur.earned >= prev.earned and cur.journal[:prev.earned] == prev.journal, 'lost decision')
    insist(cur.cleared in (prev.cleared, prev.cleared+1), 'receipt sequence')
    insist(cur.act in (prev.act, prev.act+1), 'act sequence')
    insist(cur.clock >= prev.clock and cur.level >= prev.level, 'progress reversed')
    for key, c in prev.copies.items():
        insist(c == cur.copies.get(key), 'different receipt on later read')
    for key in prev.inventory:
        insist(key in cur.inventory, 'item removed')
    if cur.act == prev.act and prev.cleared == prev.act:
        insist(cur.progress == prev.progress and cur.cooldowns == prev.cooldowns and cur.kit == prev.kit
               and cur.journal == prev.journal, 'preparation changed active hero')


def fragmented():
    """Existing multi-process fixture, intentionally interrupted in the second Forge."""
    directory = CASES / 'A01-Temoin11'
    samples = [pair(directory / suffix) for suffix in STOPS]
    rows = []
    for act, (first, last) in enumerate(samples, 1):
        if rows:
            prefix(samples[act-2][-1], first)
        prefix(first, last)
        insist(last.act == act == last.cleared and len(last.copies) == 4 * act, 'partial lot')
        last.origin(917, 0, (4,) if act > 1 else ())
        if act >= 2:
            expected = min(2, act-1)
            insist(last.kit == last.outfits[expected] and last.talents == 2, 'unapplied preparation')
            equipment(last, last.kit)
            insist(last.purse[act-1] - first.profile[0] == 120, 'duplicated or missing Forge transaction')
        rows.append(run_state(last))
    insist(samples[1][0].plans[2] != samples[1][1].plans[2], 'missing intermediate proposal')
    insist(samples[-1][0].profile[1] == 0 and samples[-1][1].profile[1] == 1, 'ending')
    return dict(mode='fragmented, one purchase, two gear changes', states=rows)


def snapshots(root, reader=Book):
    # The CLI entry point of JourneyBooks runs as __main__. Keep every
    # stamped item in the comparison within the same dataclass type.
    by_serial = {}
    for file in sorted((root/'Etapes').glob('*-?.sav')):
        insist(file.resolve().parent == (root/'Etapes').resolve(), 'unexpected file')
        number, letter = file.stem.split('-')
        book = reader(file.read_bytes(), letter, 'Editor11')
        insist(book.serial == int(number) and book.serial not in by_serial, 'bad archive')
        by_serial[book.serial] = book
    insist(by_serial, 'missing snapshots')
    captured = [by_serial[k] for k in sorted(by_serial)]
    for previous, current in zip(captured, captured[1:]):
        prefix(previous, current)
    return captured


def archive(case, stage, partial):
    base = (CASES/case).resolve()
    insist(base.parent == CASES.resolve(), 'isolated case only')
    books = snapshots(base)
    last = books[-1]
    ledgers = base/'AvantCoffre' if (base/'AvantCoffre').is_dir() else base/'Saved/BancEssai'
    newest = pair(ledgers)[-1]
    insist(last.digest == newest.digest, 'missing last write')
    missing = sorted(set(range(1, last.serial+1)) - {b.serial for b in books})
    for b in books:
        insist(len(b.copies) == len(b.inventory) == b.cleared*4 and not b.held, 'loot missing or duplicate')
        insist((b.region, b.guardian) == draw(b.seed, b.act, stage)[:2], 'changed draw')
        insist(not b.profile[1] or not b.active, 'ending while active')
        equipment(b, b.kit)
    report = dict(case=case, seed=last.seed, stage=stage, stored=len(books), missing=missing,
                  last=run_state(last), deposits=[])
    if partial:
        report.update(complete=False, checkpoints=[run_state(b) for b in books])
        return report
    records = (ledgers/'run.log').read_text('utf-8-sig').splitlines()
    person = account(records, 4)
    insist(person['changes'] == 3 and person['upgraded'] and last.profile[1] == 1, 'missing edits or ending')
    insist(len(books) == last.serial and not missing, 'unseen writes in crossing proof')
    edited = []
    for act in range(1, 5):
        bank = next(b for b in books if b.cleared == act)
        prior = books[bank.serial-2]
        insist(prior.act == act and prior.active and prior.cleared == act-1, 'prior record')
        insist(not bank.lots[act][4] and bank.active, 'first deposit')
        insist(bank.inventory.keys() == prior.inventory.keys() | {c.serial for (n, _), c in bank.copies.items()
                                                                if n == act}, 'receipt vs bag')
        bank.origin(bank.seed, 0, edited)
        row = dict(act=act, before=run_state(prior), deposited=run_state(bank),
                   boss=bank.copies[act, 4].serial)
        report['deposits'].append(row)
        if act == 4:
            break
        entry = next(b for b in books if b.act == act+1)
        ready = books[entry.serial-2]
        insist(bank.progress == ready.progress and bank.cooldowns == ready.cooldowns, 'unfrozen halt')
        insist(ready.lots[act][4] == 3 and entry.kit == ready.outfits[act], 'gear and talent proposal')
        insist(entry.progress[:4] == ready.progress[:4] and entry.cooldowns == ready.cooldowns and
               entry.journal == ready.journal and entry.alive[0] <= ready.alive[0], 'first instant')
        vital_transition(ready, entry)
        insist(entry.profile == ready.profile and entry.signature() == ready.signature(), 'duplicated debit')
        insist(ready.hero_talents == entry.talents != ready.talents, 'unchanged talents')
        changes = [(b.serial, b.profile[0] - c.profile[0]) for b, c in zip(books, books[1:])
                   if bank.serial <= b.serial < ready.serial and b.profile[0] != c.profile[0]]
        insist(len(changes) == 1 and changes[0][1] in (65, 95, 120, 170), 'unexpected charge')
        serials = [v for v in ready.worn if v]  # still old kit
        fresh = [v for v in entry.worn if v and v not in serials]
        insist(len(fresh) == 1 and fresh[0] in [item.serial for (a, _), item in bank.copies.items() if a == act],
               'no new item')
        edited.extend(fresh)
        ready.origin(bank.seed, 0, edited)
        row.update(price=changes[0][1], purchase=fresh[0], ready=run_state(ready), arrival=run_state(entry))
    last.origin(last.seed, 0, edited)
    report.update(complete=True, choices=last.earned, upgraded=person['upgraded'])
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('case')
    parser.add_argument('--stage', type=int, default=12, choices=range(1, 13))
    parser.add_argument('--partial', action='store_true')
    parser.add_argument('--combat', action='store_true')
    args = parser.parse_args()
    if args.case == 'A01-Temoin11':
        result = fragmented()
    elif args.combat:
        result = power_series(args.case)
    else:
        result = archive(args.case, args.stage, args.partial)
    print(json.dumps(result, indent=2))
