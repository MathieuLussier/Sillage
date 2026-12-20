"""Compare the seven mesh channels reloaded in Unreal and the offline audit."""
import argparse
import json
import math
from pathlib import Path
import re
import struct
import sys

root=Path(__file__).resolve().parents[1]
def audit(path):
    text=path.read_text(encoding='utf-8-sig')
    rows=re.findall(r'MotionCheck P_(\w+) corners=(\d+) uvChannels=(\d+) maxError=([.\d]+)',text)
    names={r[0] for r in rows}
    creatures=json.loads((root/'Art/CreatureCatalog.json').read_text(encoding='utf-8'))
    required={f'hero{i}' for i in range(9)}|set(creatures)
    assert names==required and len(names)==len(rows)==49,(required-names,names-required)
    assert 'Fatal error:' not in text and 'Error: ' not in text
    counts=[0]*6
    yield 'Rig, joints, actions, source_triangles, corners_read, max_error, clip_bytes, contact_bytes'
    for rig,size,channels,error in sorted(rows):
        mesh=root/f'Art/Rigs/{rig}.tri'
        pose=root/f'Content/Motions/{rig}.pose'
        sole=root/f'Content/Motions/{rig}.sole'
        assert (root/f'Content/Fleet/P_{rig}.uasset').stat().st_size>0
        with pose.open('rb') as f:
            magic,n,c,k,ground=struct.unpack('<4sIIIf',f.read(20))
            assert magic==b'SKA1' and n<=64 and math.isfinite(ground)
        data=mesh.read_bytes()
        assert data[:12]==struct.pack('<4sII',b'SKM1',n,k) and len(data)==12+k*128
        assert int(size)>0 and int(size)<=k*3 and channels=='7' and float(error)<=.000001
        if rig.startswith('hero'):
            assert c==(12 if rig=='hero5' else 11)
            assert f'HeroCheck P_{rig} pieces=5 positions colors masks ok' in text
        else:assert c==len(creatures[rig]['actions'])
        measures=[n,c,k,int(size),pose.stat().st_size,sole.stat().st_size]
        yield f'{rig}, {n}, {c}, {k}, {size}, {error}, {measures[4]}, {measures[5]}'
        counts=[v+w for v,w in zip(counts,measures)]
    yield f'TOTAL, {counts[0]}, {counts[1]}, {counts[2]}, {counts[3]}, {max(float(t[3]) for t in rows)}, {counts[4]}, {counts[5]}'

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('log',type=Path)
    parser.add_argument('--record',action='store_true')
    args=parser.parse_args()
    print('\n'.join(audit(args.log)))
    if args.record:
        sys.path.insert(0,str(root/'Art'))
        from HeroBank import verified_bake
        verified_bake(args.log.resolve().parent)
