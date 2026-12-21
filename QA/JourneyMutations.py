"""Verify that a real saved trace cannot pass with a silent campaign error.
Mutate in-memory copies only. Never alter saves or the recorded evidence.
"""
from pathlib import Path
import sys,struct,re
sys.path.insert(0,str(Path(__file__).resolve().parent))
from JourneyProof import CASES, account, engine_rows, fields, insist
from JourneyBooks import pair
from JourneySummary import dots, simultaneous
from dataclasses import replace
import copy

def verify(case):
    directory=(CASES/case).resolve()
    insist(directory.parent==CASES.resolve(),'wrong directory')
    path=directory/'Saved/BancEssai/run.log'
    records=path.read_text('utf-8-sig').splitlines()
    healthy=account(records,4,True)
    assert healthy['victory']==1 and healthy['fresh'] and len(healthy['halts'])==3
    def sample(prefix,last=False):
        found=[i for i,line in enumerate(records) if line.startswith(prefix)]
        assert found,prefix
        return found[-1] if last else found[0]
    def reject(line,change,title):
        rows=records[:];rows[line]=change
        try:account(rows,4,True)
        except ValueError as ex:
            print('REJECT',title,str(ex))
            return
        raise AssertionError(title)
    def patch(prefix,key,to,title,last=False):
        i=sample(prefix,last)
        old=fields(records[i])[key]
        new=str(to(old))
        assert new!=old
        reject(i,re.sub(r'\b'+key+'=[^ ]+',key+'='+new,records[i]),title)
    def step32(old):
        value,=struct.unpack('<I',struct.pack('<f',float(old)))
        return format(struct.unpack('<f',struct.pack('<I',value+1))[0],'.9g')
    reject(sample('CAPTURE A0-start'),'', 'missing-start-screen')
    reject(sample('PASS Normal draw'),'', 'missing-draw')
    reject(sample('PASS Every receipt'),'', 'missing-first-deposit')
    reject(sample('PASS Every receipt',True),'','unverified-last-deposit')
    reject(sample('PARCEL act=2 '),
           records[sample('PARCEL act=1 ')], 'duplicated receipt in same batch')
    patch('TRAVEL completed=','stopCount',lambda v:int(v)+1,'unexpected-fourth-halt')
    for n in (2,3,4):
        line='ENTRY act='+str(n)+' '
        patch(line,'xp',step32,'one-ulp-xp')
        patch(line,'need',step32,'one-ulp-threshold')
        patch(line,'level',lambda z:int(z)+1,'bonus-level')
        patch(line,'choices',lambda z:int(z)-1,'lost-decision')
        patch(line,'seed',lambda z:int(z)+1,'seed-change')
        patch(line,'t',lambda z:str(int(z.split(':')[0])+1)+':'+z.split(':')[1],'free-time')
        patch(line,'tree',lambda z:int(z)+1,'talent-without-edit')
    patch('PARCEL act=2 ','serial',lambda z:1,'two-sources-one-serial')
    patch('PARCEL act=1 ','model',lambda z:int(z)+1,'replayed-different-copy',True)
    patch('PARCEL act=1 ','owner',lambda z:1,'different-owner')
    patch('HISTORY act=1 ','current',lambda z:0,'lost-inventory-power',True)
    patch('TRAVEL completed=','completed',lambda z:0,'unsuccessful-process')
    i=sample('OFFER ')
    reject(sample('OFFER ',True),records[i],'replayed-offer')
    for prefix in ('PASS Single ending','PASS Every receipt','PASS Fresh game','PASS Vault open','PASS Cold launch'):
        rows=[x for x in records if not x.startswith(prefix)]
        try:account(rows,4,True)
        except ValueError as ex:print('REJECT',prefix,str(ex))
        else:raise AssertionError(prefix)
    print('Reference retained',case,'normal controls, no changes to recordings')

def verify_shop(case):
    """Corrupt a copy of the accounting evidence, never the original."""
    from JourneyBooks import settlement_plan
    directory=(CASES/case).resolve()
    insist(directory.parent==CASES.resolve() and directory.name==case,'wrong directory')
    folder=directory/'AvantCoffre'
    _,book=pair(folder)
    lines=(folder/'run.log').read_text('utf-8-sig').splitlines()
    entries,modified=settlement_plan(book, lines, 0, True)
    insist(len(entries)==len(modified)==3,'reference with three new traits required')
    def reject_change(label,other,rows,reason):
        try:
            settlement_plan(other,rows,0,True)
        except ValueError as ex:
            insist(reason in str(ex),'failed for a different reason '+str(ex))
            print('REJECT',label,str(ex))
        else:
            raise AssertionError(label)
    for record in entries:
        act=record['act']
        for group,field,reason in [('PAID','owner','owner'),('OUTFIT','slot','different piece'),
                                   ('PAID','after','account debit'),('ENTRY','tree','wrong destination')]:
            target=act+int(group=='ENTRY')
            line=next(i for i,s in enumerate(lines) if s.startswith('%s act=%d '%(group,target)))
            prior=fields(lines[line])[field]
            rows=lines[:]
            rows[line]=re.sub(r'\b'+field+'=[^ ]+',field+'='+str(1+int(prior)),rows[line])
            reject_change('A%d-%s'%(act,field),book,rows,reason)
        serial=record['serial']
        b=copy.deepcopy(book)
        b.inventory[serial]=b.copies[act,record['site']]
        reject_change('saved but not applied',b,lines,'paid inscription')
        b=copy.deepcopy(book)
        b.lots[act]=(*b.lots[act][:-1],1)
        reject_change('lost talent confirmation',b,lines,'equipment/talent')
    b=copy.deepcopy(book)
    b.revision+=1
    reject_change('extra Forge operation',b,lines,'unexplained inventory')
    insist(settlement_plan(book,lines,0,True)==(entries,modified),'fixture mutated')
    print('Reference retained, three purchases and nineteen rejected errors')


def verify_group():
    """The recorded group has both an interrupted short log and one with a middle gap."""
    case = (CASES / 'A01-QuatreActesGroupe1').resolve()
    insist(case.parent == CASES.resolve(), 'case directory')
    def reject(reason, probe, expected):
        try:
            probe()
        except ValueError as exc:
            insist(expected in str(exc), 'unrelated rejection for ' + reason)
            print('REJECT', reason, str(exc))
        else:
            raise AssertionError(reason)

    tracks = {}
    for peer, count in enumerate((0, 0, 2, 15), 1):
        folder = case / 'AvantCoffre' / ('Peer%d' % peer)
        short = (folder/'run.log').read_text('utf-8-sig').splitlines()
        full, origin = engine_rows(case, peer, short, first=True)
        insist(len(origin['absentInShort']) == count, 'unexpected fixture')
        seat = account(full, 4, strict=True)['seat']
        insist(seat not in tracks, 'duplicate seat')
        tracks[seat] = dots(full)
        _, closed = pair(folder)
        closed.origin(917, seat)
        if peer == 1:
            for name, test in (
                ('foreign session', [short[0].replace('seed=917', 'seed=918')] + short[1:]),
                ('contradictory exit', short[:-1] + ['DONE failed=1']),
                ('unexpected failure', short[:-1] + ['FAIL interrupted'] + short[-1:]),
                ('reordering', short[:1] + short[1:3][::-1] + short[3:]),
                ('duplicate first line', [short[0]] + short),
                ('missing start', short[1:]),
                ('no local record', []),
            ):
                reject(name, lambda: engine_rows(case, peer, test, first=True), 'divergent')
            reject('unfinished engine session', lambda: account(full[:-1], 4, strict=True), 'incomplete trace')
            reject('duplicate engine exit', lambda: account(full + full[-1:], 4, strict=True),
                   'unexpected interruption')
            reject('wrong owner', lambda: closed.origin(917, 1), 'wrong drop')
            test_book = copy.copy(closed)
            test_book.inventory = dict(closed.inventory)
            item = closed.copies[1, 4]
            test_book.inventory[item.serial] = replace(item, lock=1)
            reject('changed lock', lambda: test_book.origin(917, seat), 'changed traits')
            test_book.inventory[item.serial] = replace(item, lines=(0,) * 6)
            reject('lost inscription', lambda: test_book.origin(917, seat), 'changed traits')
            test_book.inventory.pop(item.serial)
            reject('missing boss item', lambda: test_book.origin(917, seat), 'piece, grade')
            original = next(row for row in full if row.startswith('PATH '))
            contradict = re.sub(r' x=[^ ]+', ' x=999', original)
            reject('two positions at one step', lambda: dots(full + [contradict]), 'changed at same step')
            closed.origin(917, seat)
        elif count:
            reject('short log alone, peer %d' % peer, lambda: account(short, 4, strict=True),
                   'incomplete trace' if peer == 3 else 'line ')
    sync = simultaneous(tracks)
    insist(len(sync) == 20, 'group witness changed')
    at = max(sync, key=lambda row: row['metres'])
    point = at['act'], at['step']
    shared, pos = tracks[2][point]
    for field, label in enumerate(('sites', 'live', 'kills', 'level')):
        other = list(shared)
        other[field] += 1
        altered = {**tracks, 2: {**tracks[2], point: (tuple(other), pos)}}
        reject('divergent ' + label, lambda: simultaneous(altered), 'different site')
    insist(simultaneous(tracks) == sync, 'fixture mutated')
    print('Reference retained, four engine logs and twenty simultaneous observations')


def verify_partial(case):
    """Change one piece of evidence in memory after binding both process logs."""
    import JourneyStages as stage
    from unittest.mock import patch

    result = stage.examine(case, 2)
    first, second = result['affected']
    insist(first['changed'] and not second['changed'] and second['boss'] != second['copy']
           and second['price'] == 95, 'need a real second-visit equal roll on a non-boss item')
    real = stage.per_act
    def reject(label, target, replacement, why):
        with patch.object(stage, target, replacement):
            try:
                stage.examine(case, 2)
            except ValueError as error:
                insist(why in str(error), 'another cause for '+label)
                print('PASS rejected', label)
            else:
                raise AssertionError(label)
    for field, value, why in [('serial', second['boss'], 'receipt'), ('site', 4, 'receipt'),
                              ('slot', (second['slot']+1)%6, 'receipt'), ('owner', 1, 'receipt'),
                              ('price', 120, 'billing'), ('op', 1, 'billing')]:
        def altered(rows, name):
            entries = real(rows, name)
            entries[2][field] = str(value)
            return entries
        reject('quote '+field, 'per_act', altered, why)
    roll = stage.replay
    def wrong_roll(item, revision, price):
        outcome = roll(item, revision, price)
        if price == 95:
            return replace(outcome, lines=(outcome.lines[0]^1, *outcome.lines[1:]))
        return outcome
    reject('silently changed roll', 'replay', wrong_roll, 'deposit')
    insist(stage.examine(case, 2) == result, 'changed reference')
    print('PASS first inscription changed, second outcome unchanged, no altered save')


if __name__ == '__main__':
    if '--partial' in sys.argv[2:]:verify_partial(sys.argv[1])
    elif '--shop' in sys.argv[2:]:verify_shop(sys.argv[1])
    else:verify(sys.argv[1])
    if '--group' in sys.argv[2:]:
        verify_group()
