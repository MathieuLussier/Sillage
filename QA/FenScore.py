"""Check the cooked Act I source bank offline. Zero device or game dependencies."""
import hashlib
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
names=set()
for i in range(53,89):
    path=root / "Content" / "Score" / f"s{i-5}.pcm"
    data=path.read_bytes()
    assert len(data)%4==0 and len(data)>12800
    names.add(hashlib.sha256(data).digest())
    channels=np.frombuffer(data,dtype="<i2").reshape((-1,2)).astype(float)/32768.
    assert np.max(abs(channels))<.99 and np.min(channels.std(axis=0))>.005, i
    assert np.max(abs(channels.mean(axis=0)))<.009, i
    if 79<=i<=81:
        assert len(channels)==(8,9,4)[i-79]*32000
        edge=np.max(abs(channels[-1]-channels[0]))
        assert edge<.06 and edge<=np.max(abs(np.diff(channels,axis=0))), (i,edge)
    else:
        assert max(abs(channels[-1]))<.01, i
assert len(names)==36
print("PASS 36 unique stereo sources, both channels, level, DC, tails, 3 loop lengths and seams")
