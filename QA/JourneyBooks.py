"""Independent v29 receipt check for isolated Journey runs and CampaignTour.

Read the known v29 layouts of isolated test cases only.
No player path, no writes and no guessing layout from untrusted lengths.
"""
import argparse
import hashlib
import json
import struct
import zlib
from dataclasses import dataclass
from pathlib import Path

from ChapterSeeds import MASK, draw, scramble
from JourneyProof import ROOT, CASES, fields, inspect, insist, engine_rows

PASSAGE = ROOT / 'Local/Phase6/Passage'
EXTENT = {'Editor11': 129192, 'CampaignTour6': 129160, 'CampaignTour12': 129192}
LOT_SIZE = 388
SITES = range(1, 9)


def verify_module(expected, *, archived=False):
    """Re-read archived evidence without swapping the live editor binary.

    Every preparation and every new result still needs the current module.
    Old evidence may be audited only against its exact immutable SHA-256.
    """
    insist(len(expected)==64 and all(c in '0123456789ABCDEF' for c in expected),
           'invalid module fingerprint')
    base = ROOT/'Local/Phase6/Modules'/expected if archived else ROOT/'Binaries/Win64'
    path = base/'UnrealEditor-Sillage.dll'
    insist(path.resolve().is_relative_to(ROOT.resolve()) and path.is_file() and
           hashlib.sha256(path.read_bytes()).hexdigest().upper()==expected, 'editor mismatch')


def slot_of(model):
    return model // 3 if model < 18 else 5 if model == 18 else model - 19 if model < 24 else model % 6


def direct_drop(seed, act, seat, site):
    insist(1 <= site <= 4, 'direct site')
    return expedition_drop(seed, act, seat, site, 0)


def expedition_drop(seed, act, seat, site, plan):
    # Ordinary tier 0, current table. The twin encounter upgrades a common
    # roll to epic without changing the rolled shape or the subgrade.
    insist(site in SITES and (site <= 4 or plan > 0), 'expedition site')
    den = site == 6 and plan % 4 == 0
    source = 3 if den or site == 4 else 2 if site in (5, 8) else 1 if site in (6, 7) else 0
    if act > 1:
        seed ^= act * 0x39BC19AD
    token = scramble(seed ^ site * 0xD1B54A35 ^ (seat + 1) * 0x85EBCA6B)
    slot = 0 if token % 100 < (4, 9, 28, 45)[source] else 1 + token // 100 % 5
    shape = scramble(token ^ 0x6EE2A579)
    house = 1 + shape % 6
    model = (slot * 3 + house - 1 if house < 4 else
             (18 if slot == 5 else 19 + slot) if house == 4 else 24 + (house - 5) * 6 + slot)
    ticket = scramble(token ^ 0xC2975A4D) % 10000
    tiers = ((5000, 2000, 500, 50), (6700, 3500, 1000, 200),
             (8100, 5100, 1900, 300), (9200, 7000, 3100, 600))[source]
    grade = max(3 if den else 0, sum(ticket < threshold for threshold in tiers))
    roll = 3 + 4 * grade + (shape >> 30)
    return house | (0x8000 if grade == 4 else grade << 4) | (roll << 6), model


def traits(piece, model, seed, act, seat, site, serial):
    """Reconstruct the ORIGINAL inscription even when a later Forge changed it."""
    key = seed ^ site * 131 ^ seat * 907 ^ ((act - 1) * 0x39BC19AD & MASK)
    key = key or ((serial * 277 + piece) & MASK)
    slot = slot_of(model)
    quality = 4 if piece & 0x8000 else (piece >> 4) & 3
    limit = 2 if quality == 4 else quality
    values, codes = [], set()

    def pick(n):
        nonlocal key
        key = scramble(key + 0x9E3779B9)
        return key % n

    for line in range(6):
        if line % 3 >= limit or (line and pick(100) >= 72):
            values.append(0)
            continue
        pool = [code for code in range(120) if code not in codes
                and (code % 10 >= 5) == (line >= 3)
                and (slot not in (1, 2, 3) or (code // 10 + slot) % 4)]
        code = pool[pick(len(pool))]
        codes.add(code)
        tier = pick(100) + quality * 2
        band = sum(tier >= mark for mark in (35, 68, 90, 102))
        ends = (4, 8, 13, 19, 26, 33)
        values.append(((code + 1) << 8) + ends[band] + pick(ends[band + 1] - ends[band]))
    return tuple(values)


@dataclass(frozen=True)
class Copy:
    piece: int
    model: int
    serial: int
    lines: tuple
    flags: int
    lock: int
    chosen: int

    def valid(self):
        house = 1 + self.model % 3 if self.model < 18 else 4 if self.model < 24 else 1 + self.model // 6
        insist(self.model < 36 and self.serial and self.piece & 15 == house, 'invalid design')
        insist(self.flags < 4 and self.lock <= 6 and self.chosen <= 6, 'lock or stamp')

    @property
    def kind(self):
        return self.piece, self.model


class Book:
    """Fixed width little-endian records, byte padding excluded from field comparisons."""
    def lot_key(self, identity, act, seat):
        # The standard route is a fresh account with a single campaign.
        return act

    def check_wardrobe(self, raw, offset, pages, schema, nxt):
        insist(1 <= pages <= 10 and schema == 1, 'unexpected test inventory')

    def __init__(self, raw, letter, layout):
        end = EXTENT[layout]
        shift = (EXTENT['Editor11'] - end) // 2
        insist(end <= len(raw) <= 64 * 1024**2, 'missing or invalid header')

        def read(fmt, pos):
            return struct.unpack_from('<' + fmt, raw, pos)

        magic, version, self.serial = read('4sIQ', 0)
        insist(magic == b'SILE' and version == 29 and self.serial, 'wrong format')
        insist(letter == ('A' if self.serial & 1 else 'B'), 'wrong alternate')
        count, tail, header = read('3I', end - 16)
        insist(len(raw) == end + LOT_SIZE * count, 'partial receipt')
        insist(zlib.crc32(raw[:end - 8]) == header, 'invalid fixed record')
        insist(zlib.crc32(raw[end:]) == tail, 'invalid receipt section')
        self.digest = hashlib.sha256(raw).hexdigest()
        self.profile = read('4i', 16)
        self.profile_casts, = read('i', 16+16)
        self.goals, = read('I', 16+36)
        self.mastery = read('9i', 16+144)
        self.seed, = read('I', 588)
        self.hero, = read('i', 588 + 8)
        self.clock = read('ii', 588 + 24)
        self.level, = read('i', 588 + 48)
        self.xp = read('ff', 588 + 80)
        self.alive = read('fff', 588 + 68)
        self.progress = (self.hero, self.clock, self.level, self.xp, self.alive)
        self.kills, self.bosses, self.casts = read('3i', 588 + 32)
        self.reward, self.dead = read('2B', 588 + 144)
        self.hand = read('3i', 588 + 148)
        self.gift, = read('i', 588 + 56212)
        self.power_ticks, = read('H', 588 + 120)
        self.power_cd, = read('f', 588 + 112)
        self.battle = read('3i', 588 + 400)
        self.perks = read('60i', 588 + 160)
        self.passives = read('20i', 588 + 56116)
        self.sigils, = read('B', 588 + 56490)
        self.charm, = read('i', 588 + 56684)
        self.dash_cd, = read('f', 588 + 124)
        self.skill_cd, = read('f', 588 + 56340)
        self.cooldowns = self.power_cd, self.dash_cd, self.skill_cd
        self.talents, = read('I', 588 + 56196)
        self.gear = read('8H', 588 + 56472)
        self.imprint = read('36HI', 588 + 59296)
        self.worn = read('6I', 60036 + 180 - shift)
        self.kit = self.talents, self.gear, self.imprint, self.worn
        self.hero_talents, = read('I', 16 + 144 + 36 + 4 * self.hero)
        self.profile_core = raw[16:16+144+72]
        self.other, = read('I', 67408 - shift)
        self.active, = read('i', 62304 - shift)
        camp = 60036
        self.game, self.act, self.cleared, self.region, self.guardian = read('16s4B', camp)
        self.spoils = {(a, i): read('HB', camp + 204 - shift + 32 * (a - 1) + 4 * (i - 1))
                       for a in range(1, 5) for i in SITES}
        self.earned, = read('H', camp + 344 - shift)
        insist(self.earned <= 320, 'journal capacity')
        self.journal = tuple(read('H4B', camp + 348 - shift + 6 * j) for j in range(self.earned))
        self.credited = None if shift else read('2i', camp + 148)
        self.purse = None if shift else read('4i', camp + 156)
        wardrobe = 63360 - shift
        schema, nxt, self.revision = read('3I', wardrobe)
        self.trees = read('9I', 16+144+36)
        slots = wardrobe+12+20*166
        active_sets = read('9B', slots+9*3*6*4)
        insist(all(x<3 for x in active_sets), 'unknown equipment set')
        self.active_copies = tuple(read('6I', slots+(hero*3+selected)*24)
                                   for hero,selected in enumerate(active_sets))
        rack = wardrobe - 728
        pages, = read('H', rack + 140)
        self.check_wardrobe(raw, wardrobe, pages, schema, nxt)
        self.capacity = 16 * pages
        self.inventory, self.lots, self.held, self.copies = {}, {}, set(), {}

        def item(at, stamp):
            piece, model = read('HB', at)
            serial, *rest = read('I6H3B', stamp)
            if not piece:
                insist(not serial, 'orphan stamp')
                return None
            record = Copy(piece, model, serial, tuple(rest[:6]), *rest[6:])
            record.valid()
            insist(serial < nxt, 'copy counter')
            return record

        for i in range(160):
            at = rack + (44 + 4 * i if i < 24 else 144 + 4 * (i - 24))
            entry = item(at, wardrobe + 12 + 20 * i)
            if entry:
                insist(i < self.capacity and entry.serial not in self.inventory, 'duplicated or hidden item')
                self.inventory[entry.serial] = entry
        # These clean profiles have no legacy overflow in the six worn cells.
        insist(not any(read('I', wardrobe + 12 + 20 * i)[0] for i in range(160, 166)), 'legacy worn cells')
        prior = 0
        self.plans, self.outfits = {}, {}
        for index in range(count):
            base = end + index * LOT_SIZE
            identity, act, seat, money, kills, changes = read('16sIIiiI', base)
            insist(any(identity) and 1 <= act <= 4 and seat < 4 and changes <= 3, 'lot identity')
            key = self.lot_key(identity, act, seat)
            insist(key not in self.lots and min(money, kills) >= 0, 'duplicated chapter or negative balance')
            self.lots[key] = identity, seat, money, kills, changes
            self.plans[key] = read('6I', base + 136)
            self.outfits[key] = (read('I', base + 40)[0] & 0x7ffffff, read('8H', base + 44),
                                 read('36HI', base + 60), self.plans[key])
            for site in SITES:
                at = base + 164 + 28 * (site - 1)
                entry = item(at, at + 4)
                held, = read('I', at + 24)
                insist(held in (0, 1) and (entry or not held), 'invalid reserve')
                if entry:
                    insist(entry.serial > prior, 'reused copy number')
                    prior = entry.serial
                    self.copies[key, site] = entry
                    if held:
                        insist(entry.serial not in self.inventory, 'in both vault and reserve')
                        self.held.add(entry.serial)
            insist((key, 4) in self.copies, 'missing boss copy')

    def origin(self, seed, seat, forge=()):
        for (act, site), c in self.copies.items():
            if site <= 4:
                insist(c.kind == direct_drop(seed, act, seat, site), 'wrong drop for owner or source')
            insist(c.lines == traits(c.piece, c.model, seed, act, seat, site, c.serial), 'wrong original traits')
            if c.serial in self.held:
                continue
            current = self.inventory.get(c.serial)
            insist(current and current.kind == c.kind, 'piece, grade, roll or reinforcement')
            if c.serial in forge:
                insist(c.lines != current.lines, 'missing reroll')
            else:
                insist(c == current, 'changed traits or lock')

    def signature(self):
        return (self.inventory, self.held, self.lots, self.copies, self.outfits, self.revision, self.capacity)

    def summary(self):
        return dict(serial=self.serial, active=self.active, profile=self.profile,
                    lots=len(self.lots), finds=len(self.copies), reserve=sorted(self.held),
                    items=len(self.inventory), revision=self.revision, sha256=self.digest)


def pair(folder, layout='Editor11', *, recovery=False):
    records = []
    for letter in 'AB':
        path = (folder / (letter + '.sav')).resolve(strict=True)
        base = CASES if layout == 'Editor11' else PASSAGE
        if recovery:
            base = ROOT / 'Local/Phase6/Coupures'
            insist(layout == 'Editor11' and folder.resolve().parents[3] == base.resolve()
                   and folder.parent.name == 'Saved' and folder.name == 'BancEssai'
                   and folder.parents[1].name in ('Act0','Act1','Act2','Act3','Act4'),
                   'isolated interrupted-write trial only')
        insist(path.is_relative_to(base.resolve()) and path.parent == folder.resolve(), 'outside isolated case')
        records.append(Book(path.read_bytes(), letter, layout))
    first, last = sorted(records, key=lambda b: b.serial)
    insist(first.serial + 1 == last.serial, 'missing alternate')
    return first, last


def company(path, players, key):
    data = path.read_bytes()
    insist(len(data) == 309404 and struct.unpack_from('<II', data) == (0x53475631, 2014), 'team extent')
    insist(zlib.crc32(data[:-4]) == struct.unpack_from('<I', data, len(data)-4)[0], 'team CRC')
    insist(data[8:24] == key and struct.unpack_from('<ii', data, 104) == ((1 << players)-1, 1),
           'different group or uncollected final receipts')
    return data


def owner_state(group, index, seed, key, *, settled=4):
    insist(1 <= settled <= 4 and index in range(4), 'missing settlement')
    # Header 112 bytes, then 4 Scores and 4 Rescues, followed by world and heroes.
    start = 256 + (1 + index) * 61716
    base = start + 59448
    insist(struct.unpack_from('<I', group, start)[0] == seed, 'company seed')
    insist(group[base:base+16] == key and group[base+16:base+18] == bytes((settled, settled)), 'company settlement')
    size, = struct.unpack_from('<H', group, base+344)
    insist(size <= 320, 'company history size')
    journal = tuple(struct.unpack_from('<H4B', group, base+348+6*j) for j in range(size))
    goods = {(a, i): struct.unpack_from('<HB', group, base+204+32*(a-1)+4*(i-1))
             for a in range(1, 5) for i in SITES}
    return goods, journal, struct.unpack_from('<4i', group, base+156)


def settlement_plan(book, rows, seat, paid):
    """Check a fresh direct journey independently of the in-engine PASS lines.

    The inventory starts empty. Each deposit contains four distinct copies.
    Equipping one piece and purchasing a trait each advance the revision once.
    Nothing else in this exercise may mutate the rack.
    """
    from JourneyForge import replay, quality
    from JourneySteps import equipment
    quotes, log, trees = {}, {}, {}
    for row in rows:
        if not row.startswith(('OUTFIT ', 'PAID ', 'ENTRY ')):
            continue
        d = fields(row)
        act = int(d['act'])
        if row.startswith('ENTRY '):
            value = int(d['tree'])
            insist(trees.setdefault(act, value) == value, 'different talents on return')
            continue
        dest = quotes if row.startswith('OUTFIT ') else log
        insist(int(d['owner']) == seat and act not in dest, 'owner or duplicate quote')
        dest[act] = d
    expected = [1, 2, 3] if paid else []
    insist(list(quotes) == list(log) == expected and list(trees) == [1, 2, 3, 4] and
           not trees[1], 'missing purchase or original tree')
    records, altered = [], []
    refs = [0]*6
    for act in range(1, 5):
        modified = act in expected
        insist(book.lots[act][-1] == (3 if modified else 0), 'equipment/talent flags')
        if not modified:
            insist(not any(book.plans[act]), 'forced equipment')
            if act < 4:
                insist(trees[act+1] == trees[act], 'unrequested talent')
            continue
        info, debit = quotes[act], log[act]
        serial = int(info['serial'])
        original = book.copies[act, int(info['site'])]
        slot, price = int(info['slot']), int(debit['cost'])
        insist(slot == slot_of(original.model) and int(info['grade']) == quality(original.piece)[0] and
               original.serial == serial == int(debit['serial']) and price == int(info['price']) and
               {1:120, 4:95, 3:65}.get(int(info['op'])) == price, 'different piece or operation')
        revision = 4*act + 2*(act-1) + 1
        desired = replay(original, revision, price)
        insist(book.inventory[serial] == desired, 'paid inscription not applied to the right copy')
        if original != desired:
            altered.append(serial)
        refs[slot] = serial
        kit = book.outfits[act]
        insist(kit[3] == tuple(refs) and kit[0] == trees[act+1] == (2,4,1)[act-1],
               'wrong destination, talent or copy')
        equipment(book, kit)
        before, after = int(debit['before']), int(debit['after'])
        insist(before-after == price and after >= 0, 'account debit')
        records.append(dict(act=act, serial=serial, site=int(info['site']), slot=slot, price=price,
                            before=before, after=after, changed=original!=desired, revision=revision,
                            tree=kit[0], prior=original.lines, applied=desired.lines))
    insist(book.revision == 16+2*len(expected), 'unexplained inventory mutation')
    return records, altered


def company_kit(data, seat, book, paid):
    start = 256 + (seat+1)*61716
    def at(fmt, offset):
        return struct.unpack_from('<'+fmt, data, start+offset)
    hero, = at('i', 8)
    tree, = at('I', 56196)
    kit = tree, at('8H',56472), at('36HI',59296), at('6I',59448+180)
    insist(hero == (3,8,6,8)[seat], 'different hero on host')
    insist(tree == book.trees[hero] and kit[-1] == book.active_copies[hero],
           'different personal and host kit')
    if paid:
        insist(kit == book.outfits[3], 'departure plan differs from final host state')
    else:
        insist(not tree and not any(kit[-1]) and not any(kit[1]), 'spontaneous host equipment')
    return hero


def journey(name, players, engine=False, *, from_steps=False):
    proof = inspect(name, players, 4, True, players > 1, engine)
    base = CASES / name
    key, group, fresh, results = None, None, set(), []
    for peer, who in enumerate(proof['people'], 1):
        seat, seed = who['seat'], int(who['seed'])
        paid = not who['visits'][0]['noEdit']
        insist(who['changes'] == (3 if paid else 0), 'unexpected number of paid halts')
        suffix = Path('Peer%d' % peer) if players > 1 else Path()
        old = base / 'AvantCoffre' / suffix
        now = base / 'Saved/BancEssai' / suffix
        alternate, new = pair(now)
        current = (now / 'run.log').read_text('utf-8-sig').splitlines()
        if from_steps:
            # Independent second source for the two final writes. Never invent
            # an archive or infer a missing receipt from the fresh adventure.
            from JourneySteps import snapshots
            insist(players == 1 and engine and not old.exists(), 'solo observer only')
            history = snapshots(base, Book)
            insist([item.serial for item in history] == list(range(1, alternate.serial + 1)),
                   'missing atomic snapshot')
            previous, closed = history[-2:]
            starts = [k for k, row in enumerate(current) if row.startswith('JOURNEY ')]
            insist(len(starts) == 2 and starts[0] == 0, 'session count')
            prior = current[:starts[1]]
        else:
            previous, closed = pair(old)
            prior = (old / 'run.log').read_text('utf-8-sig').splitlines()
        insist(current[:len(prior)] == prior, 'archived log changed')
        if engine:
            current, meta = engine_rows(base, peer, current)
            logs = meta['logs']
            if len(logs) == 3 and all('windows' in src.get('session', {}) for src in logs):
                # Two signed-off processes before re-opening the Vault. Bind the
                # archive to both traces, never just to the pre-suspension one.
                end = logs[0]['count'] + logs[1]['count']
                insist(who['returns'] == 1 and [r['resume'] for r in who['visits']] == [0, 1, 0]
                       and [r['openVault'] for r in who['visits']] == [0, 0, 1]
                       and end == len(prior), 'halt and vault process order')
            else:
                prior, _ = engine_rows(base, peer, prior, first=True)
            insist(current[:len(prior)] == prior, 'engine prefix changed')
        launch = [fields(row) for row in current[len(prior):] if row.startswith('OPEN ')]
        insist(len(launch) == 1 and int(launch[0]['serial']) == closed.serial and launch[0]['bad'] == '0',
               'unexpected cold read')
        insist(alternate.digest == closed.digest, 'lost previous save')
        insist(not closed.active and closed.profile[1::2] == (1, 4), 'incomplete profile')
        insist(new.active == 1 and (new.act, new.cleared, new.earned) == (1, 0, 0) and not any(
            p for p, _ in new.spoils.values()), 'new game inherited progress')
        insist(new.profile == closed.profile, 'permanent counters changed at restart')
        if key is None:
            key = closed.lots[1][0]
            if players > 1:
                group = company(old / 'Company.sav', players, key)
        insist(any(new.game) and new.game != key and new.game not in fresh, 'campaign identity reused')
        fresh.add(new.game)
        transactions, modified = settlement_plan(closed, prior, seat, paid)
        costs = sum(rec['price'] for rec in transactions)
        for book in previous, closed, alternate, new:
            insist(list(book.lots) == [1, 2, 3, 4] and len(book.copies) == 16, 'incomplete direct route')
            insist(not book.held and len(book.inventory) == 16 and book.capacity == 16, 'full inventory')
            insist(all(lot[:2] == (key, seat) for lot in book.lots.values()), 'wrong owner or campaign')
            book.origin(seed, seat, modified)
            insist(book.active_copies == closed.active_copies and book.trees == closed.trees,
                   'active equipment or talents changed')
            insist([(a, i, c.serial, c.model) for (a, i), c in sorted(book.copies.items())] == who['parcels'],
                   'journal receipt mismatch')
            insist(book.signature() == closed.signature(), 'deposit changed between writes')
        if group:
            goods, journal, purse = owner_state(group, seat, seed, key)
            hero = company_kit(group, seat, closed, paid)
            insist(closed.lots[4][2:4] == (purse[3], closed.profile[2]), 'group final credit')
            insist(purse[3]-costs == closed.profile[0], 'group balance')
        else:
            insist(closed.game == key and closed.seed == seed and (closed.act, closed.cleared) == (4, 4),
                   'solo identity')
            goods, journal, purse = closed.spoils, closed.journal, closed.purse
            hero = closed.hero
            insist(purse[3]-costs+closed.goals.bit_count()*5 == closed.profile[0], 'solo balance')
            if paid:
                insist(closed.kit == closed.outfits[3] == new.kit, 'solo departure plan')
        insist({k: c.kind for k, c in closed.copies.items()} == {k: v for k, v in goods.items() if v[0]},
               'personal pieces vs final simulation')
        cards = {(o >> 4, o & 15, level, power, rank) for level, power, rank, kind, o in journal if kind == 0}
        logged = set()
        for row in prior:
            d = fields(row)
            if row.startswith('HISTORY '):
                logged.add(tuple(int(d[k]) for k in ('act', 'source', 'level', 'power', 'rank')))
            if row.startswith('STOP '):
                act = int(d['act'])
                spent = sum(r['price'] for r in transactions if r['act']<act)
                insist(int(d['balance']) == purse[act-1]-spent and int(d['shards']) == purse[act-1] -
                       (purse[act-2] if act > 1 else 0), 'halt credit')
                if paid:
                    insist(transactions[act-1]['before'] == int(d['balance']), 'purchase outside owner balance')
                insist(int(d['choices']) == sum(o >> 4 <= act for *_, o in journal), 'halt journal')
        insist(logged == cards and cards and len(cards) == sum(kind == 0 for _, _, _, kind, _ in journal),
               'card history altered or duplicated')
        # A saved expedition uses the catalogue of its own build, even
        # after the next column has been introduced in the working copy.
        first_visit = who['engine']['logs'][0] if engine else {}
        stage = first_visit.get('session', {}).get('stage', 12)
        insist(4 <= stage <= 12 and all(draw(seed, i, stage)[:2] == pair_id
               for i, pair_id in who['pairs'].items()), 'draw mismatch')
        results.append(dict(seat=seat, hero=hero, transactions=transactions, paid=costs, choices=len(journal), cards=len(cards), purse=purse,
                            boss=[closed.copies[act, 4].serial for act in range(1, 5)],
                            original=[previous.summary(), closed.summary()], fresh=new.summary()))
    return dict(case=name, players=players, adventure=key.hex(), owners=results,
                **({'source': 'Etapes'} if from_steps else {}),
                company=hashlib.sha256(group).hexdigest() if group else None)


def overflow(name='A01-en03', layout='CampaignTour6'):
    base = PASSAGE / name / 'Saved/BancEssai/CampaignTour'
    insist(base.resolve().parents[3] == PASSAGE.resolve() and layout in ('CampaignTour6', 'CampaignTour12'),
           'isolated reserve case')
    prev, current = pair(base, layout)
    insist(prev.signature() == current.signature(), 'reserve changed after cold launch')
    for book in prev, current:
        insist(book.other == 719 and book.active == book.cleared == book.act == 1, 'suspended game')
        insist(book.seed == 917 and book.earned == 4 and book.profile == (543, 0, 0, 0), 'progress or balance')
        insist(book.lots == {1: (book.game, 0, 0, 0, 3)}, 'missing saved plan')
        insist(len(book.copies) == 8 and len(book.inventory) == book.capacity == 16, 'full vault')
        insist(book.held == {18, 19, 20} and book.inventory[17] == book.copies[1, 5], 'reserve claim')
        insist(book.copies[1, 3].kind == book.copies[1, 6].kind and book.copies[1, 3].serial == 15
               and book.copies[1, 6].serial == 18, 'duplicate design identity')
        insist(book.plans[1][3] == book.copies[1, 4].serial == 16, 'equipped boss piece')
        insist(all(c.kind == book.spoils[k] for k, c in book.copies.items()), 'frozen finds')
        book.origin(917, 0, (16,))
    return dict(case=name, before=prev.summary(), after=current.summary(), recovered=17,
                equipped=16, otherSeed=current.other, duplicateModelSerials=[15, 18])


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('cases', nargs='*', metavar='PLAYERS/NAME')
    parser.add_argument('--overflow', action='store_true')
    parser.add_argument('--from-steps', action='store_true', help='solo atomic observer and two engine logs')
    parser.add_argument('--engine', action='store_true')
    args = parser.parse_args()
    insist(args.cases or args.overflow, 'missing isolated proof')
    result = []
    for arg in args.cases:
        count, case = arg.split('/', 1)
        insist(1 <= int(count) <= 4, 'party count')
        result.append(journey(case, int(count), args.engine, from_steps=args.from_steps))
    ids = {x['adventure'] for x in result}
    insist(len(ids) == len(result), 'same identity for separate games')
    if args.overflow:
        result.append(overflow())
    print(json.dumps(result, indent=2))
