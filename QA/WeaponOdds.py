"""Comparer la pondération de la troisième carte avec le même pilote et la même grille."""
import argparse
import csv
import os
from pathlib import Path
import re
import shutil
import subprocess

ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Source/Sillage'
LOCAL=(ROOT/'Local').resolve()


def measure(root,folder,weight):
    command=['pwsh','-NoProfile','-File','QA/CombatCheck.ps1','-Suite','WeaponHands','-Source',str(root)]
    log=folder/f'weight-{weight}.log'
    with log.open('xb') as output:
        subprocess.run(command,cwd=ROOT,env=dict(os.environ,SILLAGE_QA_LOCAL='1',PYTHONUTF8='1'),
                       stdout=output,stderr=subprocess.STDOUT,check=True)
    rows=[]
    for line in log.read_text(encoding='utf-8-sig').splitlines():
        if not re.match(r'^H[0-8] ',line):continue
        h,*values=map(int,line[1:].split())
        assert h==len(rows) and len(values)==9 and values[0]==8192 and min(values)>=0
        assert values[1]<=values[2] and values[2]+values[3]<=values[0]
        assert values[7]==values[8]==0
        rows.append(values)
    assert len(rows)==9
    totals=list(map(sum,zip(*rows)))
    print(f'Poids {weight} sur {totals[0]} mains · aucune {totals[2]}, au moins deux {totals[3]}, niveau 2 sans option {totals[1]}')
    return rows


def compare(folder):
    folder=folder.resolve()
    if LOCAL not in folder.parents:raise ValueError('Sortie privée attendue sous Local')
    folder.mkdir(exist_ok=False,parents=True)
    # The control is compiled from a copy. No test switch, alternate
    # implementation or seed exception is added to the game.
    duplicate=folder/'Source'
    duplicate.mkdir()
    for file in SOURCE.iterdir():
        if file.suffix in ('.inl','.h','.cpp'):shutil.copyfile(file,duplicate/file.name)
    field=duplicate/'HybridDraft.inl'
    raw=field.read_bytes()
    factor=b'if(widen&&independentTrigger(r,id,supply))w*=5;'
    assert raw.count(factor)==1
    field.write_bytes(raw.replace(factor,factor.replace(b'*=5',b'*=1')))
    assert sum(x!=y for x,y in zip(raw,field.read_bytes(),strict=True))==1
    a=measure(duplicate,folder,1)
    b=measure(SOURCE,folder,5)
    assert sum(x[2] for x in a)>sum(x[2] for x in b)
    with (folder/'Mains.tsv').open('w',encoding='utf8',newline='') as out:
        writer=csv.writer(out,delimiter='\t',lineterminator='\n')
        writer.writerow(['Héros','Poids','Mains','Sans choix au niveau 2','Sans choix','Plusieurs choix',
                         'Art utilisable','Sans choix après un art','Passifs sans choix','Niveau 5 sans choix','Niveau 9 sans choix'])
        for hero in range(9):
            for weight,group in [(1,a),(5,b)]:writer.writerow([hero,weight,*group[hero]])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    compare(parser.parse_args().folder)
