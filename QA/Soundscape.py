"""Validate the complete stereo bank offline. --rebuild compares two renders.
To use --rebuild, first obtain the pinned CC0 clips via Tools/Soundtrack.py --fetch.
"""
import argparse
import hashlib
import sys
from pathlib import Path
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
BANK=ROOT/'Content/Score'
RATE=32000


def audit():
    files={f.stem:f for f in BANK.glob('*.pcm')}
    tracks={f'act{k}' for k in range(9)}|{f'surge{k}' for k in range(9)}
    base={'wind','laurel'}|{f'm{k}' for k in range(4)}|{f's{k}' for k in range(250)}
    assert set(files)==base|tracks, set(files)^(base|tracks)
    loops=tracks|{'wind','s74','s75','s76','s184'}|{f'm{k}' for k in range(4)}
    seen=set()
    for name,file in files.items():
        data=file.read_bytes()
        digest=hashlib.sha256(data).digest()
        assert digest not in seen,name
        seen.add(digest)
        x=np.frombuffer(data,dtype='<i2').reshape(-1,2).astype(float)/32768
        assert len(x)>.12*RATE and not np.array_equal(x[:,0],x[:,1]),name
        assert np.min(x.std(axis=0))>.004 and np.max(abs(x))<.96,name
        assert np.max(abs(x.mean(axis=0)))<.012,name
        if name in loops:
            assert np.max(abs(x[0]-x[-1]))<.001,name
        else:
            assert np.max(abs(x[[0,-1]]))<.001,name
    assert files['laurel'].stat().st_size==6*RATE*4
    for k in range(9):
        frames=files[f'act{k}'].stat().st_size//4
        stem=files[f'surge{k}'].stat().st_size//4
        assert abs(frames-3*stem)<=1,(k,frames,stem)
    print(f'PASS {len(seen)} unique stereo assets, level, DC, endings, {len(loops)} seamless loops')
    print('PASS 9 location/stem pairs, 24 bars vs 8 bars within 1 frame at 32000 Hz')
    return files


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--rebuild',action='store_true')
    args=parser.parse_args()
    if not __debug__:
        raise RuntimeError("Enable assertions")
    files=audit()
    if args.rebuild:
        sys.path.insert(0,str(ROOT/'Tools'))
        import Chamber
        import Soundtrack
        temp=ROOT/'Local/A17/audio/verify-score'
        temp.mkdir(parents=True,exist_ok=True)
        Chamber.SCORE=Soundtrack.SCORE=temp
        Soundtrack.render()
        for file in files.values():
            assert file.read_bytes()==(temp/file.name).read_bytes(),file.name
        print(f'PASS {len(files)} regenerated PCM files identical to the bank')
