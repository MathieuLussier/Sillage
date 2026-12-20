"""Relire le tir de Ranger entre les clés avec le maillage du fichier livré.

Contrôle géométrique local avant l'IK des pieds et l'inertie de la cape.
Les traces en jeu sont vérifiées séparément par QA/HeroTrace.py. Les
groupes de contact reprennent l'étude docs/art/Ranger02-Tir/Controle.py.
"""
from collections import defaultdict
from math import radians
from pathlib import Path
import struct
import sys

from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from HeroExport import ROOT, open_source, sha256


def parts(meshes):
    body, left, right, arrow, bow = meshes
    # Le manche commence après le dernier sommet du pouce de la main gauche.
    grip = Vector(bow['poignee'])
    unroll = Quaternion((1, 0, 0), radians(-14))
    handle = min(v.index for v in bow.data.vertices
                 if abs((unroll @ (v.co-grip)).z+.16) < .00001
                 and abs((unroll @ (v.co-grip)).xy.length-.041) < .0001)

    def group(obj, face):
        i = face.vertices[0]
        vertex = obj.data.vertices[i]
        bone = obj.vertex_groups[max(vertex.groups, key=lambda g: g.weight).group].name
        if obj == body:
            return 'body'
        if obj in (left, right):
            return 'legs'
        if obj == arrow:
            if bone == 'weapon.R':
                return 'arrow'
            return 'glove.R' if bone == 'hand.R' else 'arm.R'
        if obj.data.materials[face.material_index].name == 'Pigment fff0ca':
            return 'string'
        if bone != 'hand.L':
            return 'arm.L'
        return 'bow' if i >= handle else 'glove.L'

    result = {}
    for obj in meshes:
        result[obj] = defaultdict(list)
        for face in obj.data.polygons:
            result[obj][group(obj, face)].append(tuple(face.vertices))
    assert {name for groups in result.values() for name in groups} == {
        'glove.L', 'glove.R', 'arm.L', 'arm.R', 'arrow', 'body', 'legs', 'bow', 'string'}
    return result


def clips_at(project, names, anchors):
    data = (project/'Content/Motions/hero2.pose').read_bytes()
    magic, count, total, _, _ = struct.unpack_from('<4sIIIf', data)
    assert magic == b'SKA1' and count == len(names) and total == 11
    offset = 20+count*76
    clips = {}
    for _ in range(total):
        label, steps, _ = struct.unpack_from('<24sIf', data, offset)
        offset += 32
        frames = []
        for _ in range(steps):
            row = []
            for anchor in anchors:
                x, y, z, a, b, c, w, sx, sy, sz = struct.unpack_from('<10f', data, offset)
                offset += 40
                q, s = Quaternion((w, a, b, c)), Vector((sx, sy, sz))
                # Interpoler la position de chaque pivot, puis reconstruire la translation.
                m = Matrix.LocRotScale(Vector((x, y, z)), q, s)
                row.append((m @ anchor - anchor, q, s))
            frames.append(row)
        clips[label.rstrip(b'\0').decode()] = frames
    assert offset == len(data)
    return clips


def sample(frames, t, slide=-1, axis=None):
    f = t*(len(frames)-1)
    i = min(int(f), len(frames)-2)
    w = f-i
    row = []
    for j, ((p, q, s), (u, v, r)) in enumerate(zip(frames[i], frames[i+1])):
        if q.dot(v) < 0:
            v = -v
        turn = (q*(1-w)+v*w).normalized()
        m = Matrix.LocRotScale(None, turn, s.lerp(r, w))
        if j == slide:
            m.translation = -(m @ axis)*(p.length*(1-w)+u.length*w)
        else:
            m.translation = p.lerp(u, w)
        row.append(m)
    return row


def contacts(geometry, chain, carried):
    trees = defaultdict(list)
    for obj, (elements, weights) in geometry.items():
        pts = [sum(((chain[i] @ co)*w for i, w in joints), Vector())
               for co, joints in weights]
        for part, faces in elements.items():
            trees[part].append(BVHTree.FromPolygons(pts, faces, all_triangles=True))

    def touch(a, b):
        return any(u.overlap(v) for u in trees[a] for v in trees[b])

    forbidden = {
        'bow': ('body', 'arm.L', 'legs', 'glove.R'),
        'string': ('body', 'arm.L', 'legs', 'glove.L'),
        'glove.R': ('body',),
    }
    failures = []
    # As the shaft slides out, it still passes through the open quiver,
    # which is part of 'body'. The forearm is separate even in this phase.
    forbidden['arrow'] = ('arm.R',)
    if carried:
        forbidden['arrow'] = ('body', 'legs', 'bow', 'arm.L', 'glove.L', 'arm.R')
        if not touch('arrow', 'glove.R'):
            failures.append('open right hand')
    if not touch('bow', 'glove.L'):
        failures.append('open left hand')
    for part, others in forbidden.items():
        failures.extend(part+' / '+other for other in others if touch(part, other))
    return failures


def audit(project, control):
    source, sig, rig, actors, _ = open_source(2)
    meshes = [obj for group in actors for obj in group]
    bones = list(rig.data.bones)
    names = [b.name for b in bones]
    parent = [names.index(b.parent.name) if b.parent else -1 for b in bones]
    upper = [b.name == 'chest' or bones[names.index('chest')] in b.parent_recursive for b in bones]
    arrow, string = [names.index(k) for k in ('weapon.R', 'weapon.L')]
    nock, end = [Vector(meshes[3][key]) for key in ('encoche', 'pointe')]
    knot = Vector(meshes[4]['corde'])
    axis = (end-nock).normalized()
    anchors = [b.head_local for b in bones]
    anchors[arrow], anchors[string] = nock, knot
    clips = clips_at(project, names, anchors)
    geometry = {}
    for obj, groups in parts(meshes).items():
        ids = [names.index(g.name) for g in obj.vertex_groups]
        verts = [(v.co.copy(), [(ids[g.group], g.weight) for g in v.groups]) for v in obj.data.vertices]
        geometry[obj] = (groups, verts)

    def sweep(base, frames, arms_only=False, roll=True):
        errors = defaultdict(list)
        count = 0
        for name, t in base:
            under = sample(clips[name], t) if name else None
            for frame in frames:
                count += 1
                row = sample(clips['attack'], (frame-1)/20, arrow, axis)
                chain = []
                for j, local in enumerate(row):
                    use = upper[j] and not (arms_only and names[j] in ('chest', 'head'))
                    if under and not use:
                        local = under[j].copy()
                    local.translation += anchors[j] - local.to_3x3() @ anchors[j]
                    chain.append(chain[parent[j]] @ local if parent[j] >= 0 else local)
                if roll and 4.5 < frame < 5:
                    glove = chain[parent[arrow]] @ nock
                    t = min(1., (frame-4.5)/.19, (5-frame)/.165)
                    right = chain[names.index('pelvis')].to_3x3() @ Vector((0,1,0))
                    turn = Quaternion(right, radians(38*t*(2-t))).to_matrix().to_4x4()
                    turn.translation = glove - turn @ glove
                    chain[arrow] = turn @ chain[arrow]
                    direction = (chain[arrow].to_3x3() @ axis).normalized()
                    assert direction.cross(glove - chain[arrow] @ nock).length < .00001
                if 7 <= frame <= 9:
                    chain[string].translation += chain[arrow] @ nock - chain[string] @ knot
                    assert (chain[arrow] @ nock - chain[string] @ knot).length < 1e-5
                for issue in contacts(geometry, chain, 5 <= frame <= 9):
                    errors[issue].append((name, t, frame))
        print('samples', count, 'arms_only', arms_only,
              {k: (len(v), v[:2]) for k, v in errors.items()}, flush=True)
        return errors

    phases = [(k, t) for k in ('idle', 'walk', 'run', 'cast', 'hit', 'skill', 'dodge')
              for t in (0, .25, .5, .75)]
    frames = (5.14, 5.7, 6.3, 7.1, 7.32, 7.5, 7.72, 7.94, 8.14, 8.36, 8.56, 8.754, 8.96)
    exit_frames = [4.5+k/256 for k in range(129)]
    if control:
        assert sweep(phases, frames, arms_only=True), 'Le témoin devrait traverser une jambe'
        assert 'arrow / arm.R' in sweep([('', 0)], exit_frames, roll=False), 'Témoin sans passage de la flèche dans le bras'
    assert not sweep([('', 0)], exit_frames)
    assert not sweep([('', 0)], [3+k/16 for k in range(97)])
    assert not sweep(phases, frames)
    assert sha256(source) == sig
    print('PASS Ranger grip, string and bow, 129 extraction samples, 97 subframes and 364 layered samples')


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    audit(Path(args[0]).resolve() if args and args[0] != '--control' else ROOT, '--control' in args)
