"""Verify the staged Sillage rig exports independently of Blender and Unreal.

Distances are unscaled metres in armature space. No runtime foot locks, cloth
correction, interpolation, scene floor, impacts or artistic vote are assumed.
"""
import argparse
from collections import Counter
import hashlib
import json
import struct
from pathlib import Path
import numpy as np
from ChapterLens import STUDIO, HERE, animation, corners, matrices

BASE = ('idle', 'walk', 'run')
MOVES = ('attack', 'cast', 'skill', 'guard')
NAMES = BASE + MOVES + ('dodge', 'hit', 'death', 'rise')


def check(ok, label):
    if not ok:
        raise ValueError(label)


def blobs(base, meta):
    origin = (HERE / meta['source']).resolve()
    check(origin.is_relative_to((HERE/'docs/art/Phase6/Corps1').resolve()), 'scene')
    def read(path, expected):
        data = path.read_bytes()
        check(hashlib.sha256(data).hexdigest() == expected, str(path))
        return data
    read(origin, meta['sha256'])
    return {Path(name).suffix: read(base/name, digest) for name, digest in meta['exports'].items()}


def foot_markers(meta, soles, bones, parents, pos, ids, weights):
    stroll, stride, count = struct.unpack_from('<2fI', soles)
    check(count == len(meta['feet']) and len(soles) == 12+28*count, 'sole extent')
    check(count == {'float': 0, 'biped': 2, 'trot': 4}[meta['gait']], 'number of feet')
    check(np.allclose([stroll, stride], [meta['stride_walk'], meta['stride_run']], atol=1e-6), 'stride')
    result = []
    for i, name in enumerate(meta['feet']):
        ix, *v = struct.unpack_from('<i6f', soles, 12+28*i)
        check(0 <= ix < len(bones) and bones[ix] == name, 'sole name')
        check(parents[ix] >= 0 and parents[parents[ix]] >= 0, 'limb chain')
        rigid = pos[(ids[:, 0] == ix) & (weights[:, 0] > .999)]
        check(len(rigid), 'missing underside')
        plane = rigid[rigid[:, 2] <= float(rigid[:, 2].min()) + .002]
        points = list(map(tuple, plane))
        check(tuple(v) == min(points) + max(points), 'heel and toe')
        result.append((ix, np.asarray(v).reshape(2, 3)))
    return result


def geometry(raw, count, faces):
    pos, ids, weights = corners(raw, count, faces)
    triangles = np.frombuffer(raw, np.uint8, offset=12).reshape(faces, 128)
    corner = np.ascontiguousarray(triangles[:, 8:]).reshape(-1, 40)
    uv = np.ascontiguousarray(corner[:, 12:20]).view('<f4').reshape(faces, 3, 2)
    check(np.isfinite(uv).all() and np.all((uv >= 0) & (uv <= 1)), 'texture coordinates')
    a = uv[:, 1] - uv[:, 0]
    b = uv[:, 2] - uv[:, 0]
    degenerate_uv = int(np.count_nonzero(abs(a[:, 0]*b[:, 1] - a[:, 1]*b[:, 0]) < 1e-10))
    check(np.all(weights[:, 0] >= .2499), 'main influence')
    return pos, ids, weights, degenerate_uv


def skin(pos, ids, weights, rotation, shifts):
    out = np.zeros((len(rotation), len(pos), 3))
    # Iterate over bones to avoid a frames × vertices × matrix temporary.
    for j in range(len(rotation[0])):
        rows, influences = np.nonzero((ids == j) & (weights > 0))
        if len(rows):
            xyz = np.einsum('nij,vj->nvi', rotation[:, j], pos[rows]) + shifts[:, None, j]
            out[:, rows] += xyz * weights[rows, influences][None, :, None]
    check(np.isfinite(out).all(), 'deformed position')
    return out


def sole_samples(points, rotation, shifts):
    return np.stack([np.einsum('nij,vj->nvi', rotation[:, index], markers) + shifts[:, None, index]
                     for index, markers in points], axis=1)


def inspect(base, code):
    meta = json.loads((base/(code+'.json')).read_text('utf8'))
    raw = blobs(base, meta)
    pose = raw['.pose']
    _, n, clips, faces, low = struct.unpack_from('<4sIIIf', pose)
    check(len(meta['bones']) == n and faces == meta['triangles'] and clips == len(NAMES), 'header')
    joints = [struct.unpack_from('<48si6f', pose, 20 + 76*j) for j in range(n)]
    names = [row[0].split(bytes(1))[0].decode() for row in joints]
    parent = [row[1] for row in joints]
    check(set(names) == set(meta['bones']) and len(set(names)) == n, 'bone catalogue')
    check(parent.count(-1) == 1 and names[0] == 'root', 'hierarchy')
    check(set(meta['cloth']) == {name for name in names if name.startswith('cape')}, 'cloth chain')
    head = np.array([j[2:5] for j in joints])
    tails = np.array([j[5:8] for j in joints])
    check(np.all(np.linalg.norm(tails-head, axis=-1) > 1e-5), 'zero length')
    pos, ids, weights, flat = geometry(raw['.tri'], n, faces)
    feet = foot_markers(meta, raw['.sole'], names, parent, pos, ids, weights)
    check(abs(float(pos[:, 2].min()) - low) < .00001, 'rest bounds')
    gaps, loops, volume_errors, contacts, paths, ground = [], [], [], [], {}, {}
    frames = 0
    for clip in NAMES:
        parents, samples, _ = animation(pose, clip)
        check(parent == parents and np.isfinite(samples).all(), 'bone transforms')
        frames += len(samples)
        basis, centres = matrices(parents, samples)
        check(np.max(abs(np.linalg.det(basis) - 1)) < .0005, 'non-rigid joint')
        for j, prev in enumerate(parents):
            if prev < 0 or names[j] == 'pelvis':
                continue
            at = basis[:, j] @ head[j] + centres[:, j]
            target = basis[:, prev] @ head[j] + centres[:, prev]
            gaps.append(float(np.linalg.norm(at - target, axis=1).max()))
        mesh = skin(pos, ids, weights, basis, centres)
        if clip in BASE:
            loops.append(float(np.linalg.norm(mesh[0]-mesh[-1], axis=1).max()))
        end = len(samples)-1
        selected = [0, end, end//2, round(end*.25), round(end*.4)]
        heights = mesh[selected, :, 2]
        volume_errors.extend(abs(np.array([heights.min(), heights.max()]) - meta['bounds'][clip]))
        if clip in MOVES:
            contact = mesh[round(end*.4)]
            contacts.append(contact)
        if clip in ('walk', 'run') and feet:
            feet_xyz = sole_samples(feet, basis, centres)
            ground[clip] = [float(np.min(feet_xyz[..., 2])), float(np.max(np.min(feet_xyz[..., 2], axis=(1, 2))))]
            paths[clip] = [float(f) for f in np.ptp(feet_xyz[:, :, 0, 0], axis=0)]
    separation = min(float(np.linalg.norm(a-b, axis=1).max()) for i, a in enumerate(contacts) for b in contacts[i+1:])
    check(max(gaps) < .0005, 'detached joint')
    check(max(loops) < .0005, 'loop')
    check(max(volume_errors) < .0001, 'export vs five Blender poses')
    return dict(code=code, letter=meta['letter'], bones=n, gait=meta['gait'], feet=len(feet),
                mixed=int(np.count_nonzero(weights[:, 1] > .000001)), cloth=len(meta['cloth']),
                triangles=faces, flatUV=flat, clips=clips, samples=frames, joints=frames*n,
                maxGap=max(gaps), loop=max(loops), extentError=float(max(volume_errors)),
                closestContact=separation, strideRange=paths, uncompensatedGround=ground)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('codes', nargs='*')
    parser.add_argument('--folders', type=int, choices=(2,3,4), nargs='+', default=(2,3,4))
    args = parser.parse_args()
    codes = args.codes or ['arc%s%02d' % (k, n) for k in 'BCM' for n in range(1, 13)]
    rows = []
    for export in args.folders:
        for code in codes:
            check(len(code) == 6 and code[:3] == 'arc' and code[3] in 'BCM' and code[4:].isdigit(), 'code')
            try:
                rows.append(inspect(STUDIO / ('E%d' % export), code))
            except Exception as problem:
                raise RuntimeError('E%d %s' % (export, code)) from problem
    print(json.dumps(dict(exports=len(rows), gait=Counter(x['gait'] for x in rows),
        totals={k:sum(r[k] for r in rows) for k in ('clips','samples','joints','triangles','flatUV','mixed','feet')},
        worst={k:max(r[k] for r in rows) for k in ('maxGap','loop','extentError')},
        identicalContacts=sum(r['closestContact'] < .0001 for r in rows), rows=rows), indent=2))


if __name__ == '__main__':
    main()
