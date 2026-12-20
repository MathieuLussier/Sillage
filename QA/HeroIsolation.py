"""Reconstruire la banque dans un dossier neuf avec les neuf seules scènes."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'Art'))
import HeroBank as bank

SCRIPTS = ('HeroSources', 'HeroExport', 'HeroPortrait', 'HeroAudit', 'HeroBank',
           'BowAudit', 'MotionExport', 'MotionContacts')


def run(folder, blender):
    folder = folder.resolve()
    if (ROOT/'Local').resolve() not in folder.parents:
        raise ValueError('Choisir un nouveau dossier sous Local')
    folder.mkdir(parents=True)
    scenes = [Path('Art')/s for s in bank.SCENES]
    assert len(set(scenes)) == 9
    sources = {path: bank.digest(ROOT/path) for path in scenes}
    products = {Path(p) for i in range(9) for p in bank.paths(i)}
    meshes = {Path(p) for i in range(9) for p in bank.resources(i)}
    assert len(products)==48 and len(meshes)==54

    def copy(rel):
        src, dst = ROOT/rel, folder/rel
        assert not dst.exists() and src.resolve().is_relative_to(ROOT)
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, dst)

    for scene in scenes:
        copy(scene)
    for script in SCRIPTS:
        copy(Path('Art')/(script+'.py'))
    for rel in ('Tools/SteamArt.cjs', 'Content/Type/Cinzel.ttf', 'Art/Heroes/Unreal.json'):
        copy(rel)
    dependency = Path('Local/SteamArt/node_modules/@resvg')
    shutil.copytree(ROOT/dependency, folder/dependency)
    assert set(p.relative_to(folder) for p in folder.rglob('*.blend'))==set(scenes)
    assert not any((folder/p).exists() for p in products|meshes)

    def command(log, args):
        env = dict(os.environ, PYTHONDONTWRITEBYTECODE='1', PYTHONNOUSERSITE='1')
        env.pop('PYTHONPATH', None)
        with (folder/(log+'.log')).open('xb') as out:
            subprocess.run(args, cwd=folder, stdout=out, stderr=subprocess.STDOUT, check=True, env=env)
        print('OK', log, flush=True)

    factory = [str(blender.resolve(strict=True)), '-b', '--factory-startup', '--disable-autoexec',
               '-t', '2', '--python-exit-code', '1', '-P']
    python = [sys.executable, '-B', '-X', 'utf8', 'Art/HeroBank.py']
    stage = str(folder/'Local'/'Export')
    command('export', [*factory, 'Art/HeroExport.py', '--', stage, '--portraits', 'Final'])
    command('audit', [*factory, 'Art/HeroAudit.py', '--', stage, stage+'/Verification'])
    command('arc', [*factory, 'Art/BowAudit.py', '--', stage, '--control'])
    command('install', [*python, '--apply', stage])
    command('relire', python)
    for scene, signature in sources.items():
        assert bank.digest(ROOT/scene)==signature==bank.digest(folder/scene), scene
    for rel in sorted(products):
        assert bank.digest(ROOT/rel)==bank.digest(folder/rel), rel
    for i in range(9):
        name = f'Art/Heroes/hero{i}.json'
        assert json.loads((ROOT/name).read_text(encoding='utf8'))==json.loads((folder/name).read_text(encoding='utf8')), name
    # Bring in the cooked mesh files only after verifying every regenerated
    # byte. This last step checks bindings, it does not claim a second bake.
    for rel in sorted(meshes):
        copy(rel)
    command('unreal', [*python, '--check-bake'])
    print('PASS 9 scenes, 9 manifests, 48 regenerated files and 81 Unreal bindings')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder', type=Path)
    cli.add_argument('--blender', type=Path,
                     default=Path('C:/Program Files/Blender Foundation/Blender 5.1/blender.exe'))
    args = cli.parse_args()
    run(args.folder, args.blender)
