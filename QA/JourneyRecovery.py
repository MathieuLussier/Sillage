"""Reproduce an interrupted post-deposit write in a separate QA folder.

Only truncates a disposable COPY of the more recent alternate, never the
source. The other slot already contains a real deposit. No synthetic award,
modified profile field, fabricated checksum or injected victory.
"""
import argparse
import json
import os
import hashlib
import struct
import zlib
from JourneyBooks import Book, CASES, ROOT, fields, insist, pair

STOPS = ('AvantRepriseI', 'InterruptionII', 'AvantRepriseIII', 'Saved/BancEssai')
LEGACY = ROOT / 'Local/Phase6/Heritage/Peer94'
SIDECARS = ('Talents.sav', 'Interface.sav', 'Graphics.txt', 'Name.txt')


def where(case, act):
    insist(os.environ.get('SILLAGE_QA_LOCAL') == '1', 'isolated bench only')
    insist(case.isascii() and case.replace('-', '').replace('_', '').isalnum(), 'bad case name')
    base = (ROOT / 'Local/Phase6/Coupures').resolve()
    source = CASES / 'A01-Temoin11' / STOPS[act-1] if act else LEGACY
    destination = base / case / ('Act%d' % act) / 'Saved/BancEssai'
    insist(base.is_relative_to((ROOT / 'Local/Phase6').resolve())
           and destination.resolve().is_relative_to(base), 'bad destination')
    return source, destination


def legacy(case, mode):
    source, dest = where(case, 0)
    def read(path):
        raw = path.read_bytes()
        insist(len(raw) == 124648 and struct.unpack_from('<4sI', raw) == (b'SILE', 28), 'not a v28 file')
        insist(zlib.crc32(raw[:124640]) == struct.unpack_from('<I', raw, 124640)[0], 'v28 checksum')
        insist(struct.unpack_from('<ii', raw, 60036) == (1, 5)
               and struct.unpack_from('<iii', raw, 124588) == (1, 0, 1), 'expected both suspended slots')
        insist(struct.unpack_from('<I', raw, 588)[0] == 502 and struct.unpack_from('<I', raw, 65140)[0] == 503,
               'only the disposable GuideTrial scenario')
        return raw
    a, b = (read(source / slot) for slot in ('A.sav', 'B.sav'))
    primary = max((a, b), key=lambda data: struct.unpack_from('<Q', data, 8)[0])
    serial, = struct.unpack_from('<Q', primary, 8)
    insist(serial == 19, 'unexpected GuideTrial revision')
    names = ('A.sav', 'B.sav', *SIDECARS)
    def bundle(folder):
        hashes={}
        for leaf in names:
            path=folder/leaf
            if path.exists():
                insist(path.resolve()==path and path.is_file(), 'unexpected legacy profile link')
                hashes[leaf]=hashlib.sha256(path.read_bytes()).hexdigest()
        return hashes
    report = dict(source=source.relative_to(ROOT).as_posix(), serial=serial,
                  sha256=[hashlib.sha256(x).hexdigest() for x in (a, b)], files=bundle(source))
    if mode == 'prepare':
        insist(not dest.parents[1].exists(), 'never replace an earlier trial')
        dest.mkdir(parents=True, exist_ok=False)
        for name in ('A.sav', 'B.sav', *SIDECARS):
            path = source / name
            if path.exists():
                with (dest / name).open('xb') as output:
                    output.write(path.read_bytes())
        insist(report['files']==bundle(dest), 'incomplete legacy copy')
    if mode != 'check':
        return report
    prior=json.loads((dest.parents[1]/'Avant.json').read_text('utf-8-sig'))
    insist(all(report[k]==prior[k] for k in ('source','serial','sha256')), 'changed original ledger')
    if 'files' in prior:
        insist(prior['files']==report['files'], 'changed original sidecars')
    rows = (dest / 'run.log').read_text('utf-8-sig').splitlines()
    seen = [fields(line) for line in rows if line.startswith('OPEN ')]
    insist(len(seen) == 1 and seen[0]['serial'] == str(serial) and seen[0]['bad'] == '0', 'v28 load')
    insist(sum(line.startswith('PLAY seed=502 pilot=5 tick=0 ') for line in rows) == 1, 'v28 resume')
    insist(not any(line.startswith('FAIL ') for line in rows) and rows[-1].endswith('failed=0'), 'trial failed')
    first, last = pair(dest, recovery=True)
    insist(first.serial == serial + 1 and first.game == last.game and any(first.game), 'migration once')
    for migrated in first, last:
        new = (dest / ('A.sav' if migrated.serial & 1 else 'B.sav')).read_bytes()
        insist(migrated.active and migrated.hero == 5 and migrated.act == 1 and not migrated.cleared
               and migrated.seed == 502 and migrated.other == 503 and not migrated.lots, 'migrated adventure')
        insist(new[60036+179] == 1, 'missing provenance marker')
        insist(new[16:588] == primary[16:588], 'profile or settings changed')
        insist(new[67408:67408+59448] == primary[65140:65140+59448] and not any(new[126856:129124]),
               'other suspended run modified')
        insist(new[129124:129176] == primary[124588:124640], 'mode or persistent counters')
        insist(new[62304:67408] == primary[60036:65140], 'collection, settings or hot cache')
        if migrated is first:
            insist(new[588:60036] == primary[588:60036], 'modified preexisting run during import')
    return report | dict(first=first.summary(), last=last.summary(), secondUnmodified=True,
                         initialProgress=first.progress, resumedProgress=last.progress)


def inputs(case, act):
    source, dest = where(case, act)
    older, latest = pair(source)
    insist(older.act == older.cleared == act and older.active and older.seed == 917, 'wrong older save')
    insist(latest.progress == older.progress and older.game == latest.game, 'unexpected source')
    insist(older.journal == latest.journal and older.copies == latest.copies, 'changed deposit')
    insist(older.profile[1] == 0 and latest.profile[1] == int(act == 4), 'settlement window')
    older.origin(917, 0, (4,) if act > 1 else ())
    return source, dest, older, latest


def prepare(case, act):
    source, dest, older, latest = inputs(case, act)
    insist(not dest.parents[1].exists(), 'never replace an earlier trial')
    dest.mkdir(parents=True, exist_ok=False)
    for name in ('A.sav', 'B.sav', *SIDECARS):
        path = source / name
        if path.exists():
            insist(path.resolve().parent == source.resolve(), 'link outside source')
            data = path.read_bytes()
            if name in ('A.sav', 'B.sav'):
                if name[0] == ('A' if latest.serial & 1 else 'B'):
                    data = data[:-1]
                    try:
                        Book(data, name[0], 'Editor11')
                    except ValueError as error:
                        insist(str(error) == 'partial receipt', 'unexpected preflight result')
                    else:
                        raise ValueError('truncation accepted')
            with (dest / name).open('xb') as output:
                output.write(data)
    return dict(act=act, reference=older.summary(), interrupted=latest.summary())


def check(case, act):
    _, dest, older, latest = inputs(case, act)
    rows = (dest / 'run.log').read_text('utf-8-sig').splitlines()
    insist(not any(row.startswith('FAIL') for row in rows), 'Unreal QA failure')
    for kind, expected in [('OPEN', dict(serial=older.serial, bad=1, active=1, runs=0, seed=917)),
                           ('PLAY', dict(seed=917, pilot=older.hero, tick=older.clock[1])),
                           ('DONE', dict(failed=0, active=0))]:
        matches = [fields(row) for row in rows if row.startswith(kind + ' ')]
        insist(len(matches) == 1 and all(int(matches[0][k]) == v for k, v in expected.items()), kind)
    first, last = pair(dest, recovery=True)
    insist(first.serial >= older.serial + 1 and last.serial > latest.serial, 'no subsequent write')
    for sample in first, last:
        insist(sample.game == older.game and sample.seed == older.seed and sample.progress == older.progress,
               'changed identity, seed, hero, time, XP, shield or health')
        insist(sample.cooldowns == older.cooldowns and sample.kit == older.kit, 'changed cooldowns or character')
        insist(sample.journal == older.journal and sample.signature() == older.signature()
               and sample.purse == older.purse and sample.spoils == older.spoils, 'changed inventory or choices')
        insist(len(sample.copies) == 4 * act and sample.act == sample.cleared == act, 'missing boss')
    insist(last.profile == latest.profile and last.active == int(act < 4), 'double credit, victory or loss')
    return dict(act=act, rejected=latest.serial, recovered=older.serial, progress=last.progress,
                choices=last.earned, prepared=last.plans, timers=last.cooldowns, worn=last.worn,
                first=first.summary(), last=last.summary())


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('case')
    parser.add_argument('act', type=int, choices=range(5), help='0 for the two suspended v28 slots')
    parser.add_argument('mode', choices=('prepare', 'check', 'preflight'))
    args = parser.parse_args()
    if not args.act:
        print(json.dumps(legacy(args.case, args.mode), indent=2))
    elif args.mode == 'preflight':
        folder, _, a, b = inputs(args.case, args.act)
        print(folder, a.serial, b.serial, a.progress)
    else:
        result = (prepare if args.mode == 'prepare' else check)(args.case, args.act)
        print(json.dumps(result, indent=2))
