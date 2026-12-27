"""Audit UFS payloads and stereo output captured by the actual game mix."""
import argparse
import hashlib
import json
import math
from pathlib import Path

from JourneyProof import ROOT, fields, insist

HOME=ROOT/'Local/Phase6'


def sha(path):
    with path.open('rb') as src:
        return hashlib.file_digest(src,'sha256').hexdigest()


def chapter_receipts(stage):
    # Later edits to a shipped bank must not rewrite the old phase receipts.
    # A release receipt covers every chapter take and movement in that build.
    version,=[line.split('=',1)[1] for line in
              (ROOT/'Config/DefaultGame.ini').read_text('utf-8-sig').splitlines()
              if line.startswith('ProjectVersion=')]
    report=ROOT/'QA/Results'/version/'ChapterBank.json'
    if report.is_file() and stage==12:
        data=json.loads(report.read_text('utf8'))
        insist(data['version']==version and data['stage']==stage,'bank version')
        yield data
    else:
        for n in range(1,stage+1):
            yield json.loads((HOME/f'A{n:02}/Integration.json').read_text('utf8'))


def bank(extract,stage):
    score=extract/'Score'
    historic={p.name:sha(p) for p in (ROOT/'Content/Score').glob('*.pcm')}
    insist(len(historic)==310 and historic=={p.name:sha(p) for p in score.glob('*.pcm')},
           'legacy PCM mismatch')
    received={}
    for receipt in chapter_receipts(stage):
        for name,h in receipt['files'].items():
            if name.startswith(('Content/Motions/','Content/Score/')):
                rel=name[8:]
                insist(rel not in received and sha(extract/rel)==sha(ROOT/name)==h,rel)
                received[rel]=h
    batches=sorted(p.relative_to(extract).as_posix() for p in score.rglob('*.pcm') if p.parent!=score)
    clips=sorted(p.relative_to(extract).as_posix() for p in (extract/'Motions').glob('arc*') if p.is_file())
    insist(len(batches)==54*stage and len(clips)==6*stage and
           sorted(batches+clips)==sorted(received),'incomplete or unshipped tracks')
    return dict(legacy=len(historic),chapter=len(batches),motions=len(clips),
        sha256=hashlib.sha256(json.dumps({**historic,**received},sort_keys=True).encode()).hexdigest())


def capture(path):
    import numpy as np
    path=path.resolve()
    insist(path.is_relative_to(HOME.resolve()) and path.name=='Chapter.pcm','private capture')
    report=path.with_name('run.log')
    rows=report.read_text('utf-8-sig').splitlines()
    marker=[fields(s) for s in rows if s.startswith('SOUND ')]
    insist(marker and rows[-1].endswith('failed=0') and 'PASS Chapter stereo recording' in rows,'proof')
    meta={k:int(v) for k,v in marker[-1].items()}
    insist(meta['missing']==0 and meta['banks']>0 and 1<=meta['max']<=10 and meta['accepted']>0,'missing role')
    insist(path.stat().st_size==4*meta['frames'] and meta['frames']>32000,'stereo length')
    data=np.memmap(path,mode='r',dtype='<i2').reshape(-1,2)
    peak=0
    sum_left=sum_right=side=mono=0.
    hard=0
    for off in range(0,len(data),32000):
        clip=data[off:off+32000].astype('float64')
        peak=max(peak,float(np.max(np.abs(clip))))
        hard+=int(np.count_nonzero(np.abs(clip)>=32760))
        a,b=clip.T
        sum_left+=float((a*a).sum())
        sum_right+=float((b*b).sum())
        side+=float(((a-b)**2).sum())
        mono+=float(((a+b)**2).sum())
    insist(0<peak<32760 and hard==0 and min(sum_left,sum_right,side,mono)>0,'clipping or absent channel')
    def db(value):
        return round(20*math.log10(math.sqrt(value/len(data))/32768),3)
    return dict(file=path.relative_to(HOME).as_posix(),sound=meta,duration=len(data)/32000,
        sha256=sha(path),trace=sha(report),peak=peak,clipped=hard,
        rmsDBFS=[db(sum_left),db(sum_right)],sideDBFS=db(side/4),monoDBFS=db(mono/4))


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    how=cli.add_mutually_exclusive_group(required=True)
    how.add_argument('--bank',type=Path)
    how.add_argument('--capture',type=Path)
    cli.add_argument('--stage',type=int,choices=range(1,13))
    args=cli.parse_args()
    if args.bank:
        insist(args.stage,'stage required')
        result=bank(args.bank,args.stage)
    else:
        result=capture(args.capture)
    print(json.dumps(result,indent=2))
