"""Negative controls on in-memory copies of an actual, completed QA journey.

Never changes the source evidence. No generated case counts as an encounter.
"""
import argparse
import hashlib
import json
import re
import struct
from JourneyProof import CASES, account, engine_rows, fields, insist, resources
from ChapterViews import selection


def challenge(case):
    folder=(CASES/case).resolve()
    insist(folder.parent==CASES.resolve(),'test directory')
    file=folder/'Saved/BancEssai/run.log'
    before=hashlib.sha256(file.read_bytes()).hexdigest()
    raw=file.read_text('utf-8-sig').splitlines()
    rows,origin=engine_rows(folder,1,raw)
    result=account(rows,4,True,True)
    insist(result['changes']==3 and result['fresh'] and result['upgraded'],'needs all three paid stops')
    candidates=[]
    def reject(label,call):
        try:call()
        except ValueError as error:candidates.append(dict(subject=label,reason=str(error)))
        else:raise AssertionError('undetected change '+label)
    def amend(prefix,name,change):
        idx=next(n for n,s in enumerate(rows) if s.startswith(prefix))
        altered=list(rows)
        altered[idx:idx+1]=change(altered[idx])
        reject(name,lambda:account(altered,4,True,True))
    def change(prefix,name,field,value):
        def revise(s):
            v=fields(s)[field];next_value=str(value(v))
            insist(v!=next_value,'ineffective mutation '+name)
            return [s.replace(' '+field+'='+v,' '+field+'='+next_value)]
        amend(prefix,name,revise)
    def ulp(x):
        word=struct.unpack('<I',struct.pack('<f',float(x)))[0]
        return format(struct.unpack('<f',struct.pack('<I',word+1))[0],'.9g')
    for n in range(2,5):
        entry=f'ENTRY act={n} '
        for k in ('xp','need'):change(entry,str(n)+' '+k+' single bit',k,ulp)
        for k in ('level','choices','seed'):change(entry,str(n)+' '+k,k,lambda x:int(x)+1)
        amend('REST act=%d '%(n-1),'double departure '+str(n-1),lambda s:[s,s])
        amend('PAID act=%d '%(n-1),'second debit '+str(n-1),lambda s:[s,s])
        change('PAID act=%d '%(n-1),'cost '+str(n-1),'after',lambda x:int(x)+1)
    change('PARCEL act=1 ','foreign owner','owner',lambda x:1)
    change('PARCEL act=1 owner=0 site=2 ','copy reused at two sites','serial',lambda x:1)
    amend('PARCEL act=4 ','missing final copy',lambda s:[])
    amend('OFFER ','replayed choice',lambda s:[s,s])
    amend('PASS Journal open during comparison','missing equipment journal',lambda s:[])
    amend('PASS Journal while editing tree','missing talent journal',lambda s:[])
    amend('PASS Cancelled quote','missing cancellation',lambda s:[])
    amend('PASS Single ending','duplicated finish',lambda s:[s,s])
    amend('PASS Fresh game','no clean start',lambda s:[])
    change('JOURNEY ','quick mode submitted as real time','fast',lambda x:1)
    reject('wrong seat or divergent engine stream',lambda:engine_rows(folder,1,raw+['FAIL extra row']))
    stamp='RESOURCE visit=11 stage=12 study=0 rigs=36 signs=73/73 land=120'
    resources([stamp],12,11,False)
    for field,bad in [('visit','12'),('stage','11'),('study','1'),('rigs','35'),('signs','72/73'),('land','0')]:
        changed=re.sub(' '+field+r'=\S+',' '+field+'='+bad,stamp)
        reject('incorrect resource '+field,lambda:resources([changed],12,11,False))
    from JourneyControls import separate
    launch=rows[:next(n for n,s in enumerate(rows) if s.startswith('TRAVEL '))+1]
    duration=separate(launch,True)
    if duration:
        for heading,key,edit in [('TIMES act=1 ','step',lambda x:int(x)+1),
                                 ('TIMES act=3 ','moveSteps',lambda x:int(x)-1),
                                 ('TIMES act=4 ','combat',lambda x:float(x)+.1),
                                 ('TRAVEL ','menus',lambda x:'0s'),
                                 ('TRAVEL ','rests',lambda x:'0s'),
                                 ('TRAVEL ','haltJournal',lambda x:'0s'),
                                 ('TRAVEL ','resultJournal',lambda x:'0s')]:
            damaged=launch.copy()
            line=next(i for i,s in enumerate(damaged) if s.startswith(heading))
            old=fields(damaged[line])[key]
            damaged[line]=damaged[line].replace(' '+key+'='+old,' '+key+'='+str(edit(old)))
            reject('incorrect clock '+key,lambda:separate(damaged,True))
    counts=[len(selection(i,'All')) for i in range(1,13)]
    insist(counts==[3,4,5,6,9,12,15,18,21,26,31,36],'early draw')
    insist(hashlib.sha256(file.read_bytes()).hexdigest()==before,'real evidence changed')
    return dict(case=case,original=before,visits=len(origin['logs']),catalogues=counts,
                negativeControls=len(candidates),rejections=candidates)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('case')
    print(json.dumps(challenge(cli.parse_args().case),indent=2))
