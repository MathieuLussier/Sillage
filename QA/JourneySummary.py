"""Match observations on the same simulation step, never by the host wall clock.

Matched editor or Windows process records. Normal-speed local multiplayer under the Journey frame cap.
Sparse PATH messages do not prove continuous separation, reaction time, or
the frame rate of a normal rendering workload. No interpolation is used.
"""
import argparse
import itertools
import json
import math
import hashlib
import random
import re
import struct
from JourneyBooks import CASES, company, engine_rows, fields, insist, journey, owner_state


def elapsed(stamp):
    second, tick = map(int, stamp.split(':'))
    insist(second >= 0 and 0 <= tick < 60, 'clock')
    return 60 * second + tick


def dots(log):
    trace = {}
    for line in log:
        if not line.startswith('PATH '):
            continue
        d = fields(line)
        at = int(d['act']), elapsed(d['t'])
        shared = tuple(int(d[k]) for k in ('sites', 'live', 'kills', 'lvl'))
        position = tuple(float(d[k]) for k in ('x', 'y', 'hp'))
        insist(all(math.isfinite(value) for value in position), 'position')
        insist(trace.setdefault(at, (shared, position)) == (shared, position), 'changed at same step')
    return trace


def simultaneous(paths):
    points = set.intersection(*(set(rows) for rows in paths.values()))
    paired = []
    for point in sorted(points):
        common = {rows[point][0] for rows in paths.values()}
        insist(len(common) == 1, 'different site, live enemy count, kill count or level at %s' % (point,))
        sites, live, kills, level = common.pop()
        players = {i: rows[point][1] for i, rows in paths.items()}
        gaps = [(math.dist(a[:2], b[:2]), i, j) for (i, a), (j, b) in itertools.combinations(players.items(), 2)
                if min(a[-1], b[-1]) > 0]
        if gaps:
            distance, first, other = max(gaps)
            paired.append(dict(act=point[0], step=point[1], sites=sites, live=live, kills=kills,
                               level=level, seats=players, metres=round(distance, 3), pair=[first, other]))
    insist({p['act'] for p in paired} == {1, 2, 3, 4}, 'missing simultaneous observation')
    return paired


def relay(folder, session, records):
    # Peer 2 passes through QA/Delay.py. Reconstruct its seeded draw, not
    # a pass/fail range around an assumed packet loss percentage.
    if not session or not session['delay']:
        return None
    key = re.fullmatch(r'(?:UE|Trace)-([0-9]{8}-[0-9]{6})-1[.]log', records['file'].split('/')[-1])
    insist(key, 'unbound delay log')
    path = folder / ('Delay-'+key[1]+'.log')
    err = path.with_suffix('.err')
    insist(path.resolve().parent == err.resolve().parent == folder.resolve()
           and err.read_bytes() == b'', 'relay error')
    raw = path.read_bytes()
    stats = re.fullmatch(r'UDP packets=(\d+) lost=(\d+) duplicated=(\d+)', raw.decode('utf-8-sig').strip())
    insist(stats, 'missing delay counts')
    total, lost, duplicated = map(int, stats.groups())
    insist(0 < min(lost, duplicated) and lost+duplicated < total <= 10000000, 'impossible delay counts')
    rng = random.Random(150)
    dropped = repeated = 0
    for _ in range(total):
        if rng.random() < .03:
            dropped += 1
        else:
            rng.random()  # Jitter for this packet.
            repeated += rng.random() < .01
    insist((lost, duplicated) == (dropped, repeated), 'relay seed or loss totals changed')
    return dict(peer=2, received=total, lost=lost, duplicated=duplicated,
                queued=total-lost+duplicated, jitterMs=[35,75], repeatMs=90,
                source=path.name, sha256=hashlib.sha256(raw).hexdigest())


def measure(case, players, engine=False):
    proof = journey(case, players, engine)
    folder = CASES / case / 'AvantCoffre'
    key = bytes.fromhex(proof['adventure'])
    record = company(folder / 'Peer1/Company.sav', players, key)
    people, traces, stats, manifest = [], {}, None, None
    for peer, person in enumerate(proof['owners'], 1):
        seat = person['seat']
        lines = (folder / ('Peer%d' % peer) / 'run.log').read_text('utf-8-sig').splitlines()
        if engine:
            lines, meta = engine_rows(CASES / case, peer, lines, first=True)
            entry, = meta['logs']
            if peer == 1:
                manifest = entry.get('session')
                stats = relay(CASES / case, manifest, entry)
            else:
                insist(entry.get('session') == manifest, 'different session across players')
        entries = [fields(s) for s in lines if s.startswith('ENTRY ')]
        seed = int(entries[0]['seed'])
        insist(all((int(d['seat']), int(d['peer'])) == (seat, peer) for d in entries), 'seat changed')
        header = 256 + (seat + 1) * 61716
        hero, = struct.unpack_from('<i', record, header + 8)
        insist(0 <= hero < 9 and seat not in traces, 'invalid roster')
        traces[seat] = dots(lines)
        _, history, _ = owner_state(record, seat, seed, key)
        times = [fields(s) for s in lines if s.startswith('TIMES ')]
        insist([int(d['act']) for d in times] == [1, 2, 3, 4], 'missing time')
        phases = [dict(act=int(d['act']), travel=float(d['travel']), combat=float(d['combat']),
                       decisions=float(d['choiceReal'])) for d in times]
        summary, = [fields(s) for s in lines if s.startswith('TRAVEL ')]
        frame, = [fields(s) for s in lines if s.startswith('MARCH ')]
        last, = [fields(s) for s in lines if s.startswith('UPGRADED act=4 ')]
        card, active = int(last['power']), int(last['active'])
        ranks = [(origin >> 4, level, rank) for level, power, rank, kind, origin in history
                 if kind == 0 and power == card]
        if card >= 0:
            insist(any(a == 1 and b > 1 and rank < later <= active
                       for a, _, rank in ranks for b, _, later in ranks), 'power evidence')
        real = {name: float(summary[name].removesuffix('s')) for name in ('menus', 'rests', 'total')}
        counts = dict(samples=int(frame['samples']), medianMs=float(frame['p50'].removesuffix('ms')),
                      p95Ms=float(frame['p95'].removesuffix('ms')))
        insist(counts['samples'] > 0 and counts['p95Ms'] >= counts['medianMs'] > 0, 'clock')
        people.append(dict(peer=peer, seat=seat, hero=hero, timings=phases, seconds=real, capped=counts,
                           power=card, active=active, progression=ranks))
    joint = simultaneous(traces)
    return dict(case=case, players=players, owners=people, common=len(joint), observations=joint, relay=stats,
                duplicateHero=players > len({person['hero'] for person in people}),
                widest=max(joint, key=lambda p: p['metres']), company=proof['company'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runs', nargs='+', help='players/case')
    parser.add_argument('--engine', action='store_true')
    params = parser.parse_args()
    result = []
    for run in params.runs:
        count, case = run.split('/', 1)
        insist(count in ('2', '3', '4') and (CASES / case).resolve().parent == CASES.resolve(), 'QA folder only')
        result.append(measure(case, int(count), params.engine))
    print(json.dumps(result, indent=2))
