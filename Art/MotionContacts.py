"""Compile sole markers from the ACTUAL weighted vertices in the Blender export."""
from pathlib import Path
import struct, json
art=Path(__file__).resolve().parent
motion=art.parent/'Content'/'Motions'
def markers(code, info, *, project=None):
    if project is not None:
        return compile_soles(code,info,project/'Art',project/'Content'/'Motions')
    return compile_soles(code,info,art,motion)

def compile_soles(code, info, art, motion):
    data=(motion/(code+'.pose')).read_bytes()
    geo=(art/'Rigs'/(code+'.tri')).read_bytes()
    magic,n,clips,count,floor=struct.unpack_from('<4sIIIf',data)
    assert magic==b'SKA1' and 1<=clips<=(12 if code=="hero5" else 11) and geo[:12]==struct.pack('<4sII',b'SKM1',n,count)
    names=[struct.unpack_from('48s',data,20+76*i)[0].split(b'\0')[0].decode() for i in range(n)]
    feet=info['feet']
    out=bytearray(struct.pack('<2fI',info['stride_walk'],info['stride_run'],len(feet)))
    groups=[[] for _ in names]
    for i in range(count):
        for j in range(3):
            pos=struct.unpack_from('<5f4B4f',geo,20+i*128+j*40)
            if pos[9]>.999:groups[pos[5]].append(pos[:3])
    for foot in feet:
        ix=names.index(foot)
        points=groups[ix]
        if not points:raise ValueError((code,foot,'missing rigid sole'))
        h=min(v[2] for v in points)
        # The new boots have a bevel at 1.98 mm. Anchor to the flat
        # underside, never to a bevel corner just above the actual sole.
        tolerance=.0001 if code.startswith('hero') else .002
        bottom=[v for v in points if v[2]<=h+tolerance]
        heel=min(bottom)
        toe=max(bottom)
        out+=struct.pack('<i6f',ix,*heel,*toe)
    if 'archery' in info:
        assert code=='hero2'
        out+=struct.pack('<4s9f',b'BOW1',*(v for xyz in info['archery'] for v in xyz))
    (motion/(code+'.sole')).write_bytes(out)
    print(code,len(feet),'contacts',count,'triangles')

if __name__=='__main__':
    book=json.loads((art/'CreatureCatalog.json').read_text(encoding='utf8'))
    import sys
    from HeroSources import stride
    if "--creatures" not in sys.argv:
        for i in range(9):book[f'hero{i}']=stride(i)
        book['hero2']['archery']=json.loads((art/'Heroes'/'hero2.json').read_text(encoding='utf8'))['archery']
    for code,info in book.items():markers(code,info)
