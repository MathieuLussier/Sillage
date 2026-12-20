"""Keep only the chosen Windows build in the animation register.

The launcher version alone does not distinguish successive local candidates.
Keep paths relative to the project. The receipt and the data remain private.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
LOCAL = ROOT / 'Local'
CAPTURES = LOCAL / 'A191'
RECEIPT = 'Prise.json'


def digest(file):
    value = hashlib.sha256()
    with file.open('rb') as stream:
        for data in iter(lambda: stream.read(1024 * 1024), b''):
            value.update(data)
    return value.hexdigest()


def package(windows):
    assets = windows / 'Sillage/Content/Paks'
    files = [windows/'Sillage.exe', windows/'Sillage/Binaries/Win64/Sillage-Win64-Shipping.exe']
    if not (assets/'Sillage-Windows.pak').is_file():
        raise ValueError("Version Windows extraite attendue")
    files.extend(sorted(p for p in assets.iterdir() if p.is_file()))
    return {p.relative_to(windows).as_posix(): digest(p) for p in files}


def sources():
    bank = ROOT/'Art/Heroes/Unreal.json'
    entries = json.loads(bank.read_text(encoding='utf8'))
    for path, expected in entries.items():
        if digest(ROOT/path) != expected:
            raise ValueError(f"Cuisson des héros à reprendre pour {path}")
    inputs = [bank, ROOT/'Source/Sillage/MotionSkin.cpp', ROOT/'Source/Sillage/MotionSkin.h',
              ROOT/'Source/Sillage/WindStage.cpp', ROOT/'Source/Sillage/MotionBake.inl']
    inputs.extend(ROOT/'Source/Sillage'/path for path in (
        'MotionLab.inl','MotionProbe.h','MotionScene.h','WeaponRhythm.inl',
        'WeaponClearance.inl','Readability.h','WindStage.h','CombatWorld.inl','InputProof.inl'))
    for i in range(9):
        inputs.extend([ROOT/f'Art/Heroes/hero{i}.json', ROOT/f'Content/Motions/hero{i}.sole'])
    return {p.relative_to(ROOT).as_posix(): digest(p) for p in inputs}


def folder_id(folder):
    folder = folder.resolve()
    if folder.parent not in (CAPTURES/'Motion', CAPTURES/'Coop'):
        raise ValueError("Répertoire de prises inattendu")
    return folder.relative_to(CAPTURES).as_posix()


def store(file, contents):
    with file.open('x',encoding='utf8') as out:
        json.dump(contents, out, ensure_ascii=False, indent=2, sort_keys=True)


def outputs(folder):
    # Bind actual event tables, images, movies and displacement rows to
    # this run. A renamed or replaced clip must not inherit an old receipt.
    return {file.name:digest(file) for file in sorted(folder.iterdir())
            if file.is_file() and file.suffix in ('.csv','.skin','.jpg','.mp4','.log')}


def record(windows, folder, version, kind):
    name = folder_id(folder)
    if (kind=='coop') != name.startswith('Coop/'):
        raise ValueError(name)
    take = dict(version=version, kind=kind, files=package(windows), folder=name, outputs=outputs(folder))
    if version == current()[0] and (ROOT/'Art/Heroes/Unreal.json').is_file():
        take['sources'] = sources()
    store(folder/RECEIPT, take)


def current():
    config = (ROOT/'Config/DefaultGame.ini').read_text(encoding='utf-8-sig')
    version, = re.findall(r'^ProjectVersion=(.+)$',config,re.M)
    return version, LOCAL/'MotionMatrix'/f'{version}.json'


def select(windows):
    version, file = current()
    data = package(windows)
    inputs = sources()
    matches = []
    for path in sorted(CAPTURES.glob('*/*/'+RECEIPT)):
        proof = json.loads(path.read_text(encoding='utf8'))
        if proof['version']==version and proof['files']==data and proof.get('sources')==inputs:
            name = folder_id(path.parent)
            if proof['folder']!=name:
                raise ValueError(name)
            if proof.get('outputs')!=outputs(path.parent):
                raise ValueError(f'Prise modifiée · {name}')
            matches.append(name)
    if not matches:
        raise ValueError("Aucune prise de cet exécutable Windows")
    file.parent.mkdir(exist_ok=True)
    payload = dict(version=version, files=data, sources=inputs, captures=matches)
    if file.exists():
        if json.loads(file.read_text(encoding='utf8'))==payload:
            print("Sélection déjà à jour")
            return
        # Keep the previous local index if a new group is selected.
        previous = file.with_name(f'{version}-{digest(file)[:16]}.json')
        if previous.exists() and previous.read_bytes()!=file.read_bytes():
            raise FileExistsError(previous)
        if not previous.exists():
            previous.write_bytes(file.read_bytes())
    temp = file.with_suffix('.new')
    store(temp,payload)
    temp.replace(file)
    print(version, len(matches), "séries de la même livraison")


def build_id(windows):
    # Only a local fingerprint goes into the replay evidence. Include the
    # Windows files and all render dependencies, even at the same version.
    data=[current()[0],package(windows),sources()]
    return hashlib.sha256(json.dumps(data,sort_keys=True).encode()).hexdigest()


def replays(windows,folder,indices,stamp=None):
    folder=folder.resolve()
    if LOCAL.resolve() not in folder.parents:
        raise ValueError('Conserver les prises de partie dans Local')
    if not indices or len(set(indices))!=len(indices) or not all(0<=i<54 for i in indices):
        raise ValueError('Essais attendus entre 0 et 53, sans doublon')
    release=build_id(windows)
    if stamp is not None and stamp!=release:
        raise ValueError('Version, contenu ou sources modifiés pendant la relecture')
    results={}
    for index in indices:
        case=folder/f'{index:02}'
        proof=case/'Saved/BancEssai/InputProof'
        files=[case/k for k in ('Input.tsv','Offers.tsv','Expected.txt')]
        files.extend(proof/k for k in ('Input.tsv','run.log','hero.skin'))
        files.extend(sorted(proof.glob('*.png')))
        if any(p.is_symlink() or case not in p.resolve().parents for p in files):
            raise ValueError('Origine de prise ambiguë')
        data={f.relative_to(case).as_posix():digest(f) for f in files}
        if data['Input.tsv']!=data['Saved/BancEssai/InputProof/Input.tsv']:
            raise ValueError('Commandes différentes du témoin')
        receipt=case/RECEIPT
        take=dict(index=index,release=release,outputs=data)
        if stamp is None:
            if json.loads(receipt.read_bytes())!=take:
                raise ValueError(f'Partie {index} ou livraison différente du relevé')
        elif receipt.exists():
            raise FileExistsError(receipt)
        results[receipt]=take
    if stamp is not None:
        for path,take in results.items():
            store(path,take)
    print('Reprises',len(results),'livraison',release)


def selected():
    version, file = current()
    if not file.exists():
        return version, []
    data = json.loads(file.read_text(encoding='utf8'))
    if version!=data['version'] or data['sources']!=sources():
        raise ValueError("Le modèle ou le rendu a changé depuis les prises")
    result = []
    for name in data['captures']:
        folder = CAPTURES/name
        if folder_id(folder)!=name:
            raise ValueError(name)
        item = json.loads((folder/RECEIPT).read_text(encoding='utf8'))
        if (item['folder']!=name or item['files']!=data['files'] or item['version']!=version
                or item.get('sources')!=data['sources']):
            raise ValueError(f"Prise d’une autre livraison · {name}")
        if item.get('outputs')!=outputs(folder):
            raise ValueError(f'Prise modifiée · {name}')
        result.append((folder,item['kind']))
    return version, result


if __name__=='__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('windows', type=Path)
    mode = cli.add_mutually_exclusive_group(required=True)
    mode.add_argument('--record',type=Path)
    mode.add_argument('--select',action='store_true')
    mode.add_argument('--build-id',action='store_true')
    mode.add_argument('--replays',type=Path)
    cli.add_argument('--indices',type=int,nargs='+',default=list(range(54)))
    cli.add_argument('--stamp')
    cli.add_argument('--version')
    cli.add_argument('--kind',choices=['coop','full','combat','actions','carnage','sample','perf'])
    p = cli.parse_args()
    if p.build_id:
        print(build_id(p.windows))
    elif p.replays:
        replays(p.windows,p.replays,p.indices,p.stamp)
    elif p.select:
        select(p.windows)
    elif not (p.version and p.kind):
        cli.error('--record requires --version and --kind')
    else:
        record(p.windows,p.record,p.version,p.kind)
