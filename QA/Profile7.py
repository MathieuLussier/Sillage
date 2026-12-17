"""Compare the v7–v11 bytes with their v12 equivalents after a real game round-trip."""
from pathlib import Path
import os, struct, zlib, sys

def load(folder, version, end):
    copies = [(folder / f'{slot}.sav').read_bytes() for slot in 'AB']
    save = max(copies, key=lambda data: struct.unpack_from('<Q', data, 8)[0])
    assert struct.unpack_from('<I',save,4)[0] == version
    assert zlib.crc32(save[:end]) == struct.unpack_from('<I',save,end)[0]
    return save[:end]

def old_run(blob):
    assert len(blob) == 56600
    assert blob[56424:56472] == struct.pack("<6f", 0,0,1,0,0,0)*2
    assert not any(blob[56476:56488]+blob[56596:])
    return blob[:56424]+blob[56472:56476]+blob[56488:56596]

root = Path(__file__).resolve().parents[1]/'Local'
saved = load(Path(os.environ['LOCALAPPDATA'])/'Sillage/Saved/BancEssai/Peer99',12,114660)
assert not any(saved[57304:57384]+saved[114528:114608]), 'New hero state must start empty'
saved=saved[:57304]+saved[57384:114528]+saved[114608:]
if 'Profile11' in sys.argv:
    old=load(root/'Pre111-QA',11,114500)
    assert saved[16:] == old[16:], 'v11 payload changed'
    print('PASS v11 migration, both runs, ranks, settings, credits, records and inventory')
    sys.exit(0)
assert not any(saved[114468:]), 'records start empty'
saved = saved[:57280]+saved[57304:114424]+saved[114448:114468]
if 'Profile10' in sys.argv:
    old=load(root/'Pre192-QA',10,114420)
    assert saved[16:] == old[16:], 'v10 payload changed'
    print('PASS v10 migration, both solo slots, equipment, options and credits')
    sys.exit(0)
if 'Profile9' in sys.argv:
    old = load(root/'Pre190-QA',9,114420)
    assert saved[16:] == old[16:], 'v9 content changed'
    print('PASS v9 to v12, all 114404 payload bytes unchanged including both runs, gear, settings and credits')
    sys.exit(0)
assert not any(saved[114412:]), 'Trophies start empty'
new = saved[:57188]+saved[57280:114308]+saved[114400:114412]
if 'Profile8' in sys.argv:
    old = load(root/'Pre180-QA',8,114228)
    assert new[16:] == old[16:], 'Both original runs and entire v8 profile'
    print('PASS byte comparison with v8 profile, settings, armory, both runs, credits and preferences')
    sys.exit(0)
old = load(root/'Pre170-QA',7,114056)
assert new[16:588] == old[16:588], 'Profile and settings'
assert old_run(new[588:57188]) == old[588:57124], 'First save'
assert new[57188:57516] == old[57124:57452], 'Sessions and original armory'
assert new[57560:57616] == old[57452:57508], 'Drop counters and preferences'
assert old_run(new[57616:114216]) == old[57508:114044], 'Second save'
assert new[114216:] == old[114044:], 'Secondary state'
print('PASS byte comparison with v7 profile, settings, both runs, collection, credits and preferences')
