"""Check the original isolated 5849 offer, first in suspension then on a copy."""
import argparse
import hashlib
import json
import os
import re

from JourneyBooks import Book,verify_module
import ChapterPackage
from JourneyProof import CASES, fields, insist
from JourneyRecovery import SIDECARS


class PendingBook(Book):
    def check_wardrobe(self, raw, offset, pages, schema, nxt):
        if schema:
            super().check_wardrobe(raw, offset, pages, schema, nxt)
            return
        # SkyPendingSave creates FVoyage directly. The initial cupboard
        # does not call Arsenal::prepare before entering the first battle.
        end = offset + 12 + 166*20 + 9*3*6*4 + 12
        insist(self.seed == 5849 and nxt == pages == 1 and not self.revision and
               not any(raw[offset+12:end]), 'not an untouched empty 5849 wardrobe')


def process(folder,stage,bench,lines):
    home=folder/stage
    def data(path):
        insist(path==path.resolve() and path.is_relative_to(home),'unexpected proof path')
        return path.read_bytes()
    current=home/'Session.json'
    build=home/'Build.json'
    windows=home/'Windows.json'
    editor=build.is_file()
    insist(editor!=windows.is_file(),'ambiguous test environment')
    if editor:
        desc=json.loads(data(build))
        insist(desc['editor'] is True and desc['study']=='Pending'+stage and
               desc['module']=='UnrealEditor-Sillage.dll','wrong editor fixture')
        log=data(home/'UE.log').decode('utf-8-sig')
        marker='LogTemp: Display: SKY '
        insist([s.split(marker,1)[1] for s in log.splitlines() if marker in s]==lines and
               'LogExit: Exiting.' in log and 'Fatal error:' not in log and 'Assertion failed:' not in log,
               'unverified editor output')
        # The original pair predates process receipts. Keep its private
        # reports byte-for-byte, and never accept it as packaged output.
        if not current.exists():
            original=json.loads((ChapterPackage.ROOT/'QA/Results/2.0.0-alpha.26/Modules.json').read_bytes())
            insist(folder.name=='Offre-A01-23' and desc['sha256']==original['Editor23'],'missing session manifest')
            verify_module(desc['sha256'],archived=True)
            return None
    record=json.loads(data(current))
    def digest(file):
        return hashlib.sha256(data(file)).hexdigest().upper()
    scope={k:record[k] for k in ('editor','version','stage','module','package')}
    insist(scope['editor'] is editor and re.fullmatch(r'2[.]0[.]0-alpha[.][0-9]+(?:[.][0-9]+)*',scope['version'])
           and 1<=scope['stage']<=12,'missing release binding')
    if editor:
        insist(not record['package'] and record['module']==desc['sha256'],'module differs')
        archive=ChapterPackage.PROOFS/'Modules'/record['module']/'UnrealEditor-Sillage.dll'
        verify_module(record['module'],archived=archive.is_file())
    else:
        insist(windows.resolve()==windows and ChapterPackage.check(windows,record['module'],
               record['stage'],record['version'])==record['package'],'wrong Windows release')
    view=''
    if stage=='Load':
        pictures=[s for s in lines if s.startswith('CAPTURE restored ')]
        image=bench/'restored.png'
        view=digest(image)
        insist(len(pictures)==1 and image.stat().st_size>16384 and
               data(image).startswith(b'\x89PNG\r\n\x1a\n'),'missing restored choice')
    insist(record['exit']==0 and record['mode']==stage and record['view']==view and
           record['log']==digest(bench/'run.log') and lines[0].startswith('OPEN ') and
           lines[-1].startswith('DONE '),'unverified session')
    return dict(build=scope,log=record['log'],view=view,inputs=record['inputs'])


def validate(folder, stage):
    bench = folder/stage/'Saved/BancEssai'
    insist(bench.resolve() == bench and bench.is_dir(), 'isolated directory')
    lines = (bench/'run.log').read_text('utf-8-sig').splitlines()
    hand, = (fields(line) for line in lines if line.startswith('OFFER '))
    opened, = (fields(line) for line in lines if line.startswith('OPEN '))
    done, = (fields(line) for line in lines if line.startswith('DONE '))
    insist(done['failed'] == opened['bad'] == '0' and not any(line.startswith('FAIL ') for line in lines),
           'incomplete process')
    names = ('A.sav', 'B.sav', *SIDECARS)
    paths = [bench/k for k in names if (bench/k).is_file()]
    insist(all(f.resolve() == f for f in paths), 'outside profile')
    files = {f.name: hashlib.sha256(f.read_bytes()).hexdigest() for f in paths}
    books = sorted((PendingBook((bench/(letter+'.sav')).read_bytes(), letter, 'Editor11')
                    for letter in 'AB'), key=lambda b:b.serial)
    older, book = books
    insist(older.serial+1 == book.serial and all(not b.inventory and not b.lots and not b.copies
           for b in books), 'unexpected item, receipt or missing alternate')
    summary = book.summary()
    # Store the four counters in the same representation on both reads.
    summary['profile'] = list(book.profile)
    result = dict(stage=stage, files=files, offer=hand, book=summary)
    source=process(folder,stage,bench,lines)
    if source:
        result['process']=source
    if stage == 'Save':
        insist(not source or not source['inputs'],'nonempty initial hand')
        insist(opened['file'] == '0' and book.active and book.reward and not book.dead and
               book.seed == int(hand['seed']) == 5849 and book.casts == 1 and not book.earned and
               book.hero == 0 and book.mastery[0] == 401 and book.talents == book.trees[0] == 9,
               'not the original 5849 pending save')
        insist(book.hand == tuple(int(x) for x in hand['cards'].split(',')) and
               book.power_ticks == int(hand['power']) > 0 and
               abs(book.power_cd - float(hand['cooldown'])) < .00051 and
               hand['french'] == '1' and int(hand['waiting']) > 0,
               'pending hand or active effect not saved')
        required = ['pending offer with active power', 'suspend draft']
    else:
        before = validate(folder,'Save')
        insist(before == json.loads((folder/'Save.json').read_text('utf8')), 'original changed')
        if source:
            insist(source['build']==before['process']['build'] and source['inputs']==before['files'],
                   'different build or suspended inputs')
        else:
            insist('process' not in before,'historical pair mixed with a current launch')
        insist(hand == before['offer'] and int(opened['serial']) == before['book']['serial'] and
               opened['active'] == '1' and opened['seed'] == '5849' and
               book.serial > int(opened['serial']) and not book.active and not book.lots and
               book.profile[1] == book.goals == 1, 'changed choice or duplicate end')
        end, = (fields(line) for line in lines if line.startswith('END '))
        insist(end['seed'] == '5849' and end['runs'] == '1', 'missing abandon')
        required = ['saved talents equipment bestiary path', 'saved language and roster',
                    'restored pending offer', 'resume to draft', 'accept restored card',
                    'abandon confirmation', 'end once']
    indices = [lines.index('PASS '+label) for label in required]
    insist(indices == sorted(indices) and all(lines.count('PASS '+label) == 1 for label in required),
           'out-of-order or duplicated control')
    return result


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('case')
    cli.add_argument('stage',choices=['Save','Load'])
    a = cli.parse_args()
    path = CASES/('Offre-'+a.case)
    insist(os.getenv('SILLAGE_QA_LOCAL') == '1' and re.fullmatch('[a-zA-Z0-9_-]+', a.case) and
           path.resolve().parent == CASES.resolve(), 'QA profile only')
    proof = validate(path,a.stage)
    file = path/(a.stage+'.json')
    if file.exists():
        insist(json.loads(file.read_text('utf8')) == proof, 'changed proof')
    else:
        with file.open('x',encoding='utf8') as stream:
            json.dump(proof,stream,indent=2)
    print('PASS',a.stage,proof['offer'],proof['book']['serial'])
