"""Link a four-act run to its actual draw, screenshots and wallet.

The counters prove which instances were submitted for drawing. Whether they
stand out, teach the intended gesture or remain clear in a crowd is a separate
review of the images and a human observation, never inferred from the counters.
"""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path
from JourneyProof import ROOT, CASES, inspect, fields, insist, engine_rows
from JourneyBooks import pair
from ChapterSeeds import draw


def png(folder, name, dimensions):
    file = folder / (name + '.png')
    insist(file.resolve().parent == folder.resolve(), 'capture outside the sandbox')
    blob = file.read_bytes()
    insist(blob.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack_from('>II', blob, 16) == dimensions
           and blob[-8:-4] == b'IEND' and len(blob) > 16384, 'invalid capture '+name)
    return dict(path=file.relative_to(ROOT).as_posix(), sha256=hashlib.sha256(blob).hexdigest())


def audit(name, players, normal, require_all):
    result = inspect(name, players, 4, True, normal, True)
    case = CASES / name
    people = []
    for peer, participant in enumerate(result['people'], 1):
        suffix = Path('Peer%d' % peer) if players > 1 else Path()
        folder = case / 'Saved/BancEssai' / suffix
        archived = case / 'AvantCoffre' / suffix
        first, fresh = pair(folder)
        if archived.exists():
            _, closed = pair(archived)
            insist(first.digest == closed.digest, 'cold read did not retain last save')
        insist(first.profile[1::2] == (1, 4) and not first.active and fresh.active and
               first.profile == fresh.profile and first.signature() == fresh.signature(), 'wallet or inventory')
        raw = (folder / 'run.log').read_text('utf-8-sig').splitlines()
        rows, meta = engine_rows(case, peer, raw)
        insist(all('session' in entry for entry in meta['logs']), 'unbound sessions')
        session = meta['logs'][0]['session']
        stage = session['stage']
        insist(4 <= stage <= 12, 'a four-act preview must state its stage')
        seed = int(participant['seed'])
        expected_art = (stage * 3 + 37, stage * 10)
        for item in meta['logs']:
            if 'windows' in item['session']:
                # Packaged process traces include their own RESOURCE stamp.
                continue
            text = (ROOT / item['file']).read_text('utf-8-sig')
            mm = re.findall(r'ChapterMotion rigs=(\d+)/(\d+) stage=(\d+)', text)
            art = re.findall(r'ChapterArt signs=(\d+)/(\d+) landmarks=(\d+)/(\d+)', text)
            insist(len(mm) == len(art) == 1 and tuple(map(int, mm[0])) == (stage * 3, stage * 3, stage)
                   and tuple(map(int, art[0])) == (expected_art[0],) * 2 + (expected_art[1],) * 2,
                   'incomplete regional or action resources')
        size = (1600, 900) if players == 1 else (1024, 576)
        images, tags, marks, visible, curtain = {}, [], {}, {}, {}
        salute = {}
        expect_salute = any(s.startswith('JOURNAL controls=4 ') for s in rows)
        expect_fall = expect_salute or any(s.startswith('JOURNAL controls=3 ') for s in rows)
        qualified = any(row.startswith('RESOURCE ') for row in rows)
        if qualified:
            insist(sum(r.startswith('RESOURCE ') for r in rows) == len(meta['logs']), 'missing resource stamp')
        for n, row in enumerate(rows):
            if row.startswith('CAPTURE '):
                key = row.split()[1]
                insist(re.fullmatch('A[0-4]-[a-z]+', key), 'unexpected image name')
                insist(key not in images, 'repeated capture '+key)
                tags.append(key)
                images[key] = dict(**png(folder, key, size), line=n+1, frame=int(fields(row)['frame']))
            if row.startswith('VISIBLE '):
                data = fields(row)
                number, phase = int(data['act']), int(data['phase'])
                def convert(stamp):
                    seconds, tick = map(int, stamp.split(':'))
                    insist(0 <= tick < 60, 'bad presentation clock')
                    return seconds*60 + tick
                lag = convert(data['confirmed']) - convert(data['display'])
                key = 'A%d-%s' % (number, 'second' if phase else 'first')
                insist(1 <= number <= 4 and phase in (0,1) and int(data['shapes']) > 0
                       and 0 < float(data['due']) < 60 and lag >= 0 and (players > 1 or lag == 0)
                       and key not in visible and rows[n+1].startswith('CAPTURE '+key+' '), 'unmatched live gesture')
                visible[key] = dict(**data, delayTicks=lag)
            if row.startswith('CURTAIN '):
                data = fields(row)
                number = int(data['act'])
                key = 'A%d-fall' % number
                insist(expect_fall and number in range(1,5) and key not in curtain and
                       int(data['ruler']) == (number-1)*3+draw(seed,number,stage)[1] and
                       .46 <= float(data['pose']) <= .82 and int(data['final']) == int(number==4) and
                       rows[n+1].startswith('CAPTURE '+key+' '), 'wrong fall or capture')
                if expect_salute:
                    insist(float(data['crown']) == 0, 'a trophy overlaps the fall')
                curtain[key] = data
            if row.startswith('SALUTE '):
                data = fields(row)
                number = int(data['act'])
                prefix = 'A%d-' % number
                key = prefix+'salute'
                insist(expect_salute and prefix+'fall' in curtain and key not in salute
                       and data['ruler'] == curtain[prefix+'fall']['ruler']
                       and data['final'] == curtain[prefix+'fall']['final']
                       and rows[n+1].startswith('CAPTURE '+key+' '), 'unmatched celebration')
                when, strength = float(data['seconds']), float(data['crown'])
                if number==4:
                    insist(1.58 <= when <= 2.65 and strength==1, 'final celebration missing')
                else:
                    insist(1.25 <= when <= 1.42 and
                           (.7 <= strength <= 1 if data['ruler']=='1' else strength==0),
                           'wrong act celebration')
                salute[key] = data
            if row.startswith('OMEN '):
                data = {k: int(v) if k != 't' else v for k, v in fields(row).items()}
                kind = data['kind']
                insist(kind in (1, 2) and data['act'] in range(1, 5) and 4 <= data['pieces'] <= 6 and
                       data['site'] in ((0,) if kind == 1 else (1, 2, 3)), 'invalid instance submission')
                key = 'A%d-%s' % (data['act'], ('trace', 'sign')[kind-1])
                insist(key not in marks and rows[n+1].startswith('CAPTURE '+key+' '), 'missing omen capture')
                marks[key] = data
        regions, pending = [], []
        for act in range(1, 5):
            region, guardian = draw(seed, act, stage)[:2]
            insist(participant['pairs'][act] == (region, guardian), 'draw changed')
            prefix = 'A%d-' % act
            sequence = ['trace', 'sign', 'entry', 'arena', 'first', 'second']
            if act == 4:
                sequence += ['farewell', 'fall', 'results'] if expect_fall else ['farewell', 'results']
            else:
                sequence += ['fall', 'stop', 'prepared']
            if expect_salute:
                sequence.insert(sequence.index('fall')+1,'salute')
            wanted = [prefix + s for s in sequence]
            have = [key for key in tags if key in wanted]
            insist(have == [key for key in wanted if key in tags], 'phase order')
            missing = [key for key in wanted if key not in images or
                       (key in wanted[:2] and key not in marks)]
            if qualified:
                opening = prefix+'opening'
                if opening not in images:
                    missing.append(opening)
                elif prefix+'trace' in images:
                    insist(images[opening]['line'] < images[prefix+'trace']['line'], 'opening out of order')
                for tag in ('first','second'):
                    if prefix+tag not in visible and prefix+tag not in missing:
                        missing.append(prefix+tag)
            if expect_fall and prefix+'fall' not in curtain and prefix+'fall' not in missing:
                missing.append(prefix+'fall')
            if expect_salute and prefix+'salute' not in salute and prefix+'salute' not in missing:
                missing.append(prefix+'salute')
            pending.extend(missing)
            regions.append(dict(act=act, district=(act-1)*3+region, guardian=(act-1)*3+guardian,
                                submitted=have, missing=missing))
        insist('A0-vault' in images and 'A4-results' in images and
               tags.index('A0-vault') > tags.index('A4-results'), 'no vault after results')
        wallets = [fields(line) for line in rows if line.startswith('BALANCE ')]
        paid = sum(int(data['cost']) for data in participant['paid'].values())
        goal = 0 if players > 1 else 5*first.goals.bit_count()
        # Co-op stores each participant's credit watermark on the receipt.
        # Solo commits purse and paidCoins on the campaign itself.
        gross = first.lots[4][2] if players > 1 else first.purse[3]
        if players == 1:
            insist(first.credited == (first.kills, gross), 'solo campaign credit')
        account = first.profile[0]
        insist(account == gross + goal - paid, 'record balance vs earned, awarded and spent')
        if wallets:
            insist(len(wallets) == 1 and tuple(int(wallets[0][k]) for k in ('seat', 'earned', 'goals', 'account')) ==
                   (participant['seat'], gross, goal, account), 'results vs wallet')
        else:
            pending.append('balance')
        if require_all:
            insist(not pending, 'missing samples '+','.join(pending))
        people.append(dict(peer=peer, seat=participant['seat'], module=session['module'], stage=stage,
                           earned=gross, goals=goal, paid=paid, balance=account, walletObserved=bool(wallets),
                           regions=regions, signs=marks, renderedGestures=visible, images=images, missing=pending))
        if expect_fall:
            people[-1]['falls'] = curtain
        if expect_salute:
            people[-1]['celebrations'] = salute
    return dict(case=name, players=players, samples=people, full=all(not p['missing'] for p in people))


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('case')
    cli.add_argument('--players', type=int, choices=range(1, 5), default=1)
    cli.add_argument('--normal-speed', action='store_true')
    cli.add_argument('--complete', action='store_true')
    args = cli.parse_args()
    print(json.dumps(audit(args.case, args.players, args.normal_speed, args.complete), indent=2))
