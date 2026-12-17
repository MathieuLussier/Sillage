"""Run after the 1.11.0 Verify, Showcase and four-player scenarios. Only read test profiles."""
import os
from pathlib import Path
import struct
import zlib

bench = Path(os.environ['LOCALAPPDATA']) / 'Sillage' / 'Saved' / 'BancEssai'


def latest(peer):
    folder = bench / (f'Peer{peer}' if peer else '')
    records = []
    for letter in 'AB':
        path = folder / f'{letter}.sav'
        if not path.exists():
            continue
        data = path.read_bytes()
        magic, version, serial = struct.unpack_from('<IIQ', data)
        if version != 12:
            continue
        assert magic == 0x454C4953 and len(data) == 114664
        assert zlib.crc32(data[:-4]) == struct.unpack_from('<I', data, 114660)[0]
        difficulty, = struct.unpack_from('<i', data, 57280)
        scores = struct.unpack_from('<8i', data, 114628)
        assert 0 <= difficulty <= 3 and min(scores) >= 0 and max(scores[4:]) <= 10
        records.append((serial, difficulty, scores))
    assert records, 'No v12 test saves in ' + str(folder)
    return max(records)[1:]


assert latest(0)[0] == 1, 'Verify should keep the Veteran choice after a restart'
print('PASS saved Veteran in solo, CRC checked')
scores = latest(95)[1]
assert scores[4] == 10 and scores[0] >= 1
print('PASS separate Survival wave and Campaign chapter records')
for i in range(1, 5):
    assert latest(i)[1][1] >= 1, 'Veteran wave record missing for peer ' + str(i)
print('PASS all four profiles saved the Veteran wave record')
