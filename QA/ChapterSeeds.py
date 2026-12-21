"""Predict the pre-fallback campaign draws and prepare short reproducible QA lists.

The first three terrains are retained from alpha.25, including when only one
guardian is open. Geometry and traversal must be validated in the engine.
"""
import json
from itertools import product

MASK = (1 << 32) - 1
PLANS = (74, 53, 143, 101)
ACTS = range(1, 5)
KINDS = range(1, 4)


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def fen(seed):
    seed &= MASK
    x = ((seed ^ (seed >> 16)) * 0x7FEB352D) & MASK
    return x ^ (x >> 15)


def scramble(seed):
    x = (fen(seed) * 0x846CA68B) & MASK
    return x ^ (x >> 16)


def draw(seed, chapter, stage=12):
    require(1 <= seed <= MASK and chapter in ACTS and chapter <= stage <= 12, 'unavailable')
    key = seed ^ (chapter * 0x9E3779B9 & MASK)
    variants = 1 + (stage - chapter) // 4
    region = fen(seed) % 255 % 3 if chapter == 1 else scramble(key ^ 0xDD940759) % variants
    boss = scramble(key ^ 0x51D7348D) % variants
    route = scramble(key ^ 0xF1C6CE1D) % 4
    return region + 1, boss + 1, PLANS[route]


def route(seed, stage=12):
    return tuple(draw(seed, i, stage) for i in ACTS if i <= stage)


def describe(seed, stage=12):
    return dict(seed=seed, draws=route(seed, stage))


def matrix():
    # Each row is one ordinary seed. Pair columns occupy disjoint bit ranges.
    # Reserve a row for variant 2 in all four chapters (A08 and final proof).
    witnesses, rows, all_second = {}, {}, {}
    target = ((2, 2),) * 4
    for seed in range(1, 65537):
        world = route(seed)
        pairs = tuple(key[:2] for key in world)
        rows.setdefault(pairs, seed)
        for i, key in enumerate(world, 1):
            witnesses.setdefault((i, *key), seed)
        if pairs == target:
            all_second.setdefault(12, seed)
        if 8 not in all_second and tuple(key[:2] for key in route(seed, 8)) == target:
            all_second[8] = seed
        if len(all_second) == 2 and len(witnesses) == 144 and seed >= 917:
            break
    require(set(witnesses) == set(product(ACTS, KINDS, KINDS, PLANS)), 'missing combination')
    require(set(all_second) == {8, 12}, 'missing variant 2')
    require(tuple(pair[:2] for pair in route(917)) == ((2, 3), (2, 3), (2, 1), (1, 2)),
            'drift from saved entry trace')
    # 9 is the mathematical minimum for 9 couples per act. Search only the
    # stored draw signatures, without starting a game or testing win rates.
    def signature(keys):
        return sum(1 << (i * 9 + 3 * (r - 1) + g - 1) for i, (r, g) in enumerate(keys))
    table = [[] for _ in range(9)]
    for pairs, number in rows.items():
        (r, g) = pairs[0]
        table[(r - 1) * 3 + g - 1].append((number, signature(pairs)))
    def pack(taken, chosen):
        if len(chosen) == 9:
            return chosen if taken == (1 << 36) - 1 else None
        slot = next(i for i in range(9) if not (taken >> i) & 1)
        for s, mask in table[slot]:
            if not taken & mask:
                full = pack(taken | mask, chosen + [s])
                if full:
                    return full
    sample = pack(signature(target), [all_second[12]])
    require(sample and len(set(sample)) == 9, 'incomplete sample')
    pairs = {(act, r, g) for s in sample for act, (r, g, _) in enumerate(route(s), 1)}
    require(pairs == set(product(ACTS, KINDS, KINDS)), 'incomplete sample')
    # Check that later alphas never select a still-locked boss or area.
    opening = {}
    for stage in range(1, 13):
        availability = set()
        for s in set(witnesses.values()):
            for act, (r, g, p) in enumerate(route(s, stage), 1):
                require((g - 1) * 4 + act <= stage and
                        (act == 1 or (r - 1) * 4 + act <= stage), 'premature content')
                require(p == draw(s, act)[2], 'boss affected layout draw')
                availability.add((act, r, g))
        expected = {(i, r, g) for i, r, g in product(ACTS, KINDS, KINDS)
                    if (g - 1) * 4 + i <= stage and (i == 1 or (r - 1) * 4 + i <= stage)}
        require(availability == expected, 'incomplete stage %s' % stage)
        opening[stage] = len(availability)
    return dict(method='Python model before geometry fallback, no gameplay claim',
                stageCouples=opening, secondAtA08=describe(all_second[8], 8),
                reference=describe(917), tours=[describe(s) for s in sample],
                plans=[[*key, s] for key, s in sorted(witnesses.items())])


if __name__ == '__main__':
    print(json.dumps(matrix(), indent=2))
