"""Failure injection on throwaway copies. Never edit an artist's scene or real assets."""
import json
from pathlib import Path
import shutil
import sys
import tempfile
from unittest.mock import patch

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'Art'))
import HeroBank as bank

hero = 1
code = f'hero{hero}'
outputs = bank.paths(hero)
meshes = bank.resources(hero)
index = f'Art/Heroes/{code}.json'


def copy(src, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dest)


def blocked(function, word):
    try:
        function()
    except ValueError as err:
        assert word in str(err), str(err)
        return
    raise AssertionError('unexpected overwrite')


def stage(name, change=False):
    folder = bank.ROOT / 'Local' / name
    verify = folder / 'Verification'
    verify.mkdir(parents=True)
    data = json.loads((root/index).read_text(encoding='utf8'))
    for p in outputs:
        copy(root/p, folder/p)
    if change:
        for p in outputs[:2]:
            with (folder/p).open('ab') as f:
                f.write(b'fixture')
            data['outputs'][p] = bank.digest(folder/p)
    result = data.pop('verification')
    result.update(sha256=data['sha256'], actions=list(data['samples']))
    for dest, record in ((folder, data), (verify, result)):
        (dest/(code+'.json')).write_text(json.dumps(record), encoding='utf8')
    return folder


def test():
    active = bank.ROOT
    assert active.is_relative_to(root/'Local') and active != root
    ledger = bank.receipt().relative_to(active)
    held = [index, *outputs, *meshes, ledger]
    for p in held:
        copy(root/p, active/p)
    def pristine():
        assert all(bank.digest(active/p) == bank.digest(root/p) for p in held)
    same = stage('baseline')
    bank.apply(same,[hero])
    bank.plan_bake(same,[hero],False)
    assert (same/'HeroMask.txt').read_text() == '0' and not (same/'BeforeInstall').exists()
    blocked(lambda: bank.apply(active, [hero]), 'hors Local')
    pristine()

    # An edit outside the pipeline always wins over the staged version.
    pending = stage('retouched',True)
    for path in (outputs[0], outputs[-1], meshes[-1]):
        (active/path).write_bytes(b'artist')
        blocked(lambda: bank.apply(pending,[hero]), 'conservée')
        assert (active/path).read_bytes() == b'artist'
        copy(root/path, active/path)
    pristine()

    # A failure on the second replacement must restore the first one.
    pending = stage('rollback',True)
    install = bank.install
    def interrupt(target, data):
        if target == active/outputs[1]:
            raise OSError('test failure')
        install(target,data)
    with patch.object(bank,'install',interrupt):
        try:
            bank.apply(pending,[hero])
        except OSError as err:
            assert str(err)=='test failure'
        else:
            raise AssertionError('interrupt not reached')
    pristine()

    # A missing asset is repairable and does not authorize rewriting a neighbour.
    (active/meshes[1]).unlink()
    repair = stage('repair')
    bank.plan_bake(repair,[hero],False)
    assert int((repair/'HeroMask.txt').read_text()) == 1<<hero
    copy(root/meshes[1], active/meshes[1])
    bank.verified_bake(repair)
    pristine()

    # Simulate new export inputs. An interrupted import must still be
    # scheduled on the next invocation, even when no new .tri is needed.
    revised = stage('new',True)
    bank.apply(revised,[hero])
    for name in ('first','again'):
        attempt = active/'Local'/name
        attempt.mkdir()
        bank.plan_bake(attempt,[hero],False)
        assert int((attempt/'HeroMask.txt').read_text()) == 1<<hero
        for path in (*meshes,ledger):
            assert bank.digest(attempt/'BeforeBake'/path)==bank.digest(root/path)
    blocked(lambda: bank.check_bake([hero]), 'relecture')
    held_input = active/outputs[0]
    saved = held_input.read_bytes()
    held_input.write_bytes(b'changed')
    blocked(lambda: bank.verified_bake(attempt), 'différent')
    held_input.write_bytes(saved)
    (active/meshes[0]).write_bytes(b'new baked mesh')
    bank.verified_bake(attempt)
    bank.check_bake([hero])
    assert (active/ledger).read_bytes() != (root/ledger).read_bytes()
    before = json.loads((root/ledger).read_text(encoding='utf8'))
    changed = {p for p,v in bank.bindings().items() if before[p]!=v}
    assert changed == {*outputs[:2],meshes[0]}, changed


if __name__=='__main__':
    with tempfile.TemporaryDirectory(dir=root/'Local') as temp:
        with patch.object(bank,'ROOT',Path(temp).resolve()):
            test()
    print('PASS guarded edits, rollback, missing asset, backup, recovery and exact hero mask')
