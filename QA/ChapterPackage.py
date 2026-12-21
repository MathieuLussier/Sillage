"""Bind private Windows observations to the launcher, actual game and cooked files."""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
PROOFS=ROOT/'Local/Phase6'
FILES=('Sillage.exe','Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe')
PAKS='Sillage/Content/Paks/'


def require(condition,label):
    if not condition:raise ValueError(label)


def digest(file):
    with file.open('rb') as stream:return hashlib.file_digest(stream,'sha256').hexdigest().upper()


def inventory(base):
    base=Path(base).resolve()
    pack=base/PAKS
    cooked=sorted(f.relative_to(base).as_posix() for f in pack.iterdir() if f.is_file())
    require(all(PAKS+asset in cooked for asset in ('global.utoc','global.ucas','Sillage-Windows.pak',
        'Sillage-Windows.utoc','Sillage-Windows.ucas')),'missing packaged content')
    items={}
    for path in list(FILES)+cooked:
        file=(base/path).resolve()
        require(file.is_relative_to(base) and file.is_file() and file.stat().st_size>0,'missing package file')
        items[path]=dict(bytes=file.stat().st_size,sha256=digest(file))
    return items


def signature(items):
    return hashlib.sha256(json.dumps(items,sort_keys=True,separators=(',',':')).encode()).hexdigest().upper()


def load(file):
    file=Path(file).resolve()
    require(file.is_relative_to(PROOFS.resolve()) and file.name.startswith('Windows'),'invalid package reference')
    data=json.loads(file.read_text('utf-8-sig'))
    items=data['files']
    require(data['fingerprint']==signature(items) and FILES[0] in items and FILES[1] in items,'package digest')
    required={PAKS+s for s in ('global.ucas','global.utoc','Sillage-Windows.pak','Sillage-Windows.ucas','Sillage-Windows.utoc')}
    require(required.issubset(items) and all((name in FILES or re.fullmatch(PAKS+r'[^/\\]+',name)) and
        item['bytes']>0 and re.fullmatch('[A-F0-9]{64}',item['sha256']) for name,item in items.items()),'cooked index')
    return data


def check(file,shipping,stage,version=None):
    data=load(file)
    require(data['files'][FILES[1]]['sha256']==shipping,'Windows game mismatch')
    require(1<=stage<=12 and data['stage']==stage and (not version or data['version']==version),'wrong Windows revision')
    return data['fingerprint']


def record(base,target):
    target=Path(target).resolve()
    require(target.is_relative_to(PROOFS.resolve()) and target.name.startswith('Windows') and target.suffix=='.json',
            'keep observations private')
    version=re.search(r'^ProjectVersion=(.+)$',(ROOT/'Config/DefaultGame.ini').read_text('utf8'),re.M).group(1).strip()
    stage=int(re.search(r'int PublishedChapterStage=(\d+);',(ROOT/'Source/Sillage/Campaign.h').read_text('utf8')).group(1))
    # Launcher must already have passed ASTRA and the PowerShell resource check.
    import os,subprocess
    require(os.name=='nt' and os.environ.get('SILLAGE_QA_LOCAL')=='1','isolated Windows session only')
    subprocess.run([str(Path(os.environ['SystemRoot'])/'System32/WindowsPowerShell/v1.0/powershell.exe'),
        '-NoProfile','-NonInteractive','-Command',
        'if([Diagnostics.FileVersionInfo]::GetVersionInfo($env:SILLAGE_QA_EXE).ProductVersion -cne $env:SILLAGE_QA_VERSION){exit 1}'],
        env=dict(os.environ,SILLAGE_QA_EXE=str(Path(base).resolve()/FILES[0]),SILLAGE_QA_VERSION=version),check=True,timeout=15)
    files=inventory(base)
    data=dict(version=version,stage=stage,files=files,fingerprint=signature(files))
    with target.open('x',encoding='utf8') as out:json.dump(data,out,indent=2)
    return check(target,files[FILES[1]]['sha256'],stage,version)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('windows',type=Path)
    mode=cli.add_mutually_exclusive_group(required=True)
    mode.add_argument('--record',type=Path)
    mode.add_argument('--compare',type=Path)
    args=cli.parse_args()
    if args.record:print(record(args.windows,args.record))
    else:
        ref=load(args.compare)
        require(inventory(args.windows)==ref['files'],'different package on disk')
        print(ref['fingerprint'])
