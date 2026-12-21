"""Relire les deux lancements de Passage et les deux carnets v29.

Les états de départ sont injectés, y compris dans le Windows extrait.
Aucun de ces diagnostics ne vaut traversée normale. L’éditeur produit en
plus un journal UE. Le Windows doit fournir deux index du même paquet.
"""
import argparse
import hashlib
import json
import struct
import re

import ChapterPackage

from JourneyBooks import PASSAGE, ROOT, pair, overflow, verify_module
from JourneyProof import fields, insist


def sha(data):
    return hashlib.sha256(data).hexdigest()


def loss(folder, mode):
    before, after = pair(folder, 'CampaignTour12')
    insist(mode in ('Death', 'Abandon'), 'loss mode')
    insist((before.active, before.dead, after.active, after.dead) ==
           (1, 0, 0, int(mode == 'Death')), 'loss flags')
    insist(before.profile == (0, 0, 0, 0) and after.profile == (5, 1, 0, 0)
           and before.game == after.game and before.signature() == after.signature(), 'loss inventory')
    for book in before, after:
        insist(book.seed == 917 and book.other == 719 and book.act == 3 and book.cleared == 2,
               'suspended game changed')
        insist(book.lots == {a: (book.game, 0, 0, 0, 0) for a in (1, 2)}, 'unearned receipt')
        insist(not book.held and set(book.inventory) == set(range(1, 9)) and
               set(book.copies) == {(a, i) for a in (1, 2) for i in range(1, 5)}, 'lost or extra item')
        insist({k: c.kind for k, c in book.copies.items()} == {k: v for k, v in book.spoils.items() if v[0]},
               'receipt vs awarded finds')
        book.origin(917, 0)
    return dict(before=before.summary(), after=after.summary(), otherSeed=after.other,
                bosses=[after.copies[a, 4].serial for a in (1, 2)])


def receipt(raw,record,meta,index,previous,images):
    rows=raw.decode('utf-8-sig').splitlines()
    files=record['saves']
    insist(set(files)=={'A.sav','B.sav'} and all(re.fullmatch('[A-F0-9]{64}',v) for v in files.values()),
           'incomplete alternating saves')
    expected=dict(resume=bool(index),exit=0,count=len(rows),hash=sha(raw).upper(),module=meta['hash'],
                  package=meta['package'],incoming=previous,saves=files,images=images)
    insist(expected==record,'wrong process, saved inputs, captures or transcript')
    return files


def verify_setup(case, meta, archived, windows):
    modern=meta.get('format')==2
    insist(meta['editor'] is (not windows) and meta['resume'] is False and meta['lang'] in ('fr','en')
           and meta['large'] is True and meta['loss'] in ('','Abandon','Death'),'scope or display options')
    if modern:
        insist(1<=meta['stage']<=12 and (not meta['loss'] or meta['stage']>=3) and
               re.fullmatch(r'2\.0\.0-alpha\.[0-9]+(?:\.[0-9]+)*',meta['version']),'stage or version')
        insist({p.name for p in case.glob('Trace*')}==
               {f'Trace{i}.log{ext}' for i in (0,1) for ext in ('','.json')}, 'missing or extra trace')
    if windows:
        insist(modern and not archived and {p.name for p in case.glob('Windows*')}==
               {'Windows0.json','Windows1.json'},'packaged observations only')
        for i in range(2):
            path=case/f'Windows{i}.json'
            insist(path.resolve()==path and ChapterPackage.check(
                   path,meta['hash'],meta['stage'],meta['version'])==meta['package'],'wrong cooked assets')
    else:
        insist(not list(case.glob('Windows*')) and not meta.get('package'),'mixed editor and Windows files')
        modules=json.loads((ROOT/'QA/Results/2.0.0-alpha.26/Modules.json').read_bytes())
        insist(meta['hash'] in modules.values(), 'unknown editor')
        if not modern:
            insist('format' not in meta and not list(case.glob('Trace*')) and meta['hash'] in
                   {modules.get('Editor12'),modules.get('Editor13')},'missing process records')
        verify_module(meta['hash'], archived=archived)
    return modern


def check_loss(rows,mode):
    pause='PASS Pause keeps the interrupted third chapter'
    cancel='PASS First confirmation cancelled'
    confirm='PASS Second confirmation requires explicit submit'
    stops=[i for i,row in enumerate(rows) if row==pause]
    ending,=(i for i,row in enumerate(rows) if row.startswith('END '))
    if mode=='Death':
        insist(not stops and cancel not in rows and confirm not in rows,'wrong ending')
    else:
        insist(len(stops)==2 and rows.count(cancel)==rows.count(confirm)==1 and
               stops[0]<rows.index(cancel)<stops[1]<rows.index(confirm)<ending,
               'missing cancellation or explicit second confirmation')
    for label in ('Three unbanked finds, eight secured, no ending',
                  'Loss in III preserves both receipts and every copy',
                  'Result compares against the profile immediately before finish',
                  'Reopen after loss, exactly I and II with both boss copies, other adventure intact',
                  'No resurrection or repeated finish'):
        insist(rows.count('PASS '+label)==1,'missing loss observation: '+label)


def audit(name, *, archived=False, windows=False):
    case = (PASSAGE/name).resolve(strict=True)
    folder = (case/'Saved/BancEssai/CampaignTour').resolve(strict=True)
    insist(case.parent == PASSAGE.resolve() and folder.parents[2] == case, 'outside isolated cases')
    def data(path):
        insist(path.resolve(strict=True).is_relative_to(case), 'unexpected file')
        return path.read_bytes()
    receipts = [json.loads(data(case/f'Module{i}.json')) for i in range(2)]
    meta, again = receipts
    insist(again == dict(meta, resume=True), 'different setup')
    modern=verify_setup(case,meta,archived,windows)
    previous={}
    captures=[]
    mode = meta['loss']
    marker = 'LogTemp: Display: SKY '
    lines, sources, images = [], [], {}
    for i in range(2):
        if modern:
            trace=data(case/f'Trace{i}.log')
            raw=trace
            rows=trace.decode('utf-8-sig').splitlines()
            captures.append(sha(trace))
        if not windows:
            raw = data(case/f'UE{i}.log')
            log = raw.decode('utf-8-sig')
            observed = [s.split(marker, 1)[1] for s in log.splitlines() if marker in s]
            insist('LogExit: Exiting.' in log and 'Fatal error:' not in log and 'Assertion failed:' not in log
                   and (not modern or observed==rows),'editor session differs')
            rows=observed
        insist(rows and rows[0].startswith('OPEN ') and rows[-1].startswith('DONE ') and fields(rows[-1])['failed']=='0'
               and sum(s.startswith('DONE ') for s in rows)==sum(s.startswith('OPEN ') for s in rows)==1
               and not any(s.startswith('FAIL ') for s in rows),'unclean process')
        shots={}
        opened = fields(rows[0])
        insist(int(opened['file']) == i and not int(opened['bad']) and
               int(opened['runs']) == int(bool(mode) and i == 1), 'missing cold launch')
        for row in rows:
            if not row.startswith('CAPTURE '):
                continue
            key = row.split()[1]
            insist(key.isalpha() and key not in images, 'duplicate or unexpected image')
            blob = data(folder/(key + '.png'))
            insist(blob.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack_from('>II', blob, 16) == (1600, 900)
                   and blob[-8:-4] == b'IEND' and len(blob) >= 16384, 'partial capture')
            images[key] = sha(blob)
            shots[key]=images[key].upper()
        if modern:
            insist(rows.count('PASS Large text active for this case')==1,'text enlargement not active')
            previous=receipt(trace,json.loads(data(case/f'Trace{i}.log.json')),meta,i,previous,shots)
        sources.append(sha(raw))
        lines += rows
    if modern:
        insist(previous=={key:sha(data(folder/key)).upper() for key in ('A.sav','B.sav')},'saved slots changed')
    insist(lines == data(folder/'run.log').decode('utf-8-sig').splitlines(), 'engine vs short log')
    ends = [fields(s) for s in lines if s.startswith('END ')]
    if mode:
        insist(set(images) == ({'lost', 'closed'} | ({'confirm'} if mode == 'Abandon' else set())),
               'wrong loss captures')
        insist(len(ends) == 1 and int(ends[0]['cause']) == (11 if mode == 'Death' else -1)
               and int(ends[0]['runs']) == 1 and lines.count('PASS Large text active for this case') == 2
               and 'PASS Last loss view rendered before exit' in lines, 'incomplete loss')
        check_loss(lines,mode)
        proof = loss(folder, mode)
    else:
        insist(set(images) == {'stop', 'gear', 'powers', 'origin', 'forecast', 'quote', 'talents', 'reserve',
                               'return'} and not ends, 'missing reserve views or premature ending')
        for expected in ('Host 2013 to 2014, pending hand, halt and next map on disk',
                         'Eight copies, four in reserve, no conversion and no early ending',
                         'Receipt and mutation survive re-read and replay',
                         'Reject corrupted and truncated personal reserves',
                         'Return to exact comparison, no charge, no simulation tick',
                         'Cancelled quote does not roll, spend or change the revision',
                         'One charge, one revision, actual traits retained in the proposal',
                         'Branch refunded and reassigned once','Recovered exact reserved copy into the free slot',
                         'Injected II entry, exactly the saved XP, threshold, ranks and confirmed tree'):
            insist(lines.count('PASS '+expected)==1,'missing reserve check: '+expected)
        proof = overflow(name, 'CampaignTour12')
        entries = [fields(s) for s in lines if s.startswith('ENTRY ')]
        x, y = pair(folder, 'CampaignTour12')
        insist(len(entries) == 1 and x.journal == y.journal and x.xp == y.xp and x.level == y.level == 8
               and x.game == y.game, 'lost halt')
        entry = entries[0]
        insist([int(entry[k]) for k in ('act', 'level', 'gear', 'choices')] == [2, y.level, 2, y.earned]
               and struct.pack('<ff', *(float(entry[k]) for k in ('xp', 'need'))) == struct.pack('<ff', *y.xp),
               'XP bits changed')
        proof.update(level=y.level, xp=y.xp, choices=y.earned)
    return dict(case=name, kind=mode or 'Reserve', hashes=sources, module=meta,
                scope='injected Windows' if windows else 'injected editor',transcripts=captures,
                images=images, contents=proof)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('names', nargs='+')
    source=parser.add_mutually_exclusive_group()
    source.add_argument('--archived', action='store_true')
    source.add_argument('--windows', action='store_true')
    args = parser.parse_args()
    print(json.dumps([audit(case, archived=args.archived,windows=args.windows) for case in args.names], indent=2))
