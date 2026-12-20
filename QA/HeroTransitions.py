"""Comparer les gestes entre deux poses du jeu (bancs -SkinTrace, 60 Hz).

Le contrôle des semelles mesure talon et pointe dans le monde. Le reste
suit les pivots dans le repère du personnage, hors translation, rotation
et échelle de l'acteur. Une grande vitesse peut appartenir au geste voulu.
Conserver les bornes séparées pour l'attaque, la technique et le demi-tour.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import struct

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
HERO = 1 << 32
POSE = np.dtype([('name','S48'),('parent','<i4'),('pivot','<f4',3),('end','<f4',3)])


def body(hero):
    key = f'Content/Motions/hero{hero}.pose'
    data = (ROOT/key).read_bytes()
    manifest = json.loads((ROOT/f'Art/Heroes/hero{hero}.json').read_bytes())
    assert hashlib.sha256(data).hexdigest() == manifest['outputs'][key].lower()
    magic, count, *_ = struct.unpack_from('<4sIIIf', data)
    assert magic == b'SKA1'
    rig = np.frombuffer(data, dtype=POSE, count=count, offset=20)
    names = [key.decode() for key in rig['name']]
    pivots = np.column_stack([rig['pivot'], np.ones(count)])
    return names, pivots


def local(path, hero):
    names, points = body(hero)
    raw = np.fromfile(path, dtype='<f4').reshape(-1,4+3*len(names),4).astype(np.float64)
    assert np.isfinite(raw).all() and len(raw)==360
    assert np.array_equal(raw[:,0,1], 24+361*hero+np.arange(360))
    assert (raw[:,0,0]==2101).all() and (raw[:,0,2]==hero).all() and (raw[:,0,3]==len(names)).all()
    axes = raw[:,1:4,:3]
    scale = np.linalg.norm(axes[:,0],axis=1)
    assert np.all(scale>0) and np.all(scale<500)
    basis = axes/scale[:,None,None]
    assert np.max(abs(basis @ basis.transpose(0,2,1)-np.eye(3)))<1.e-5
    # Each material row is a displacement from the instance matrix.
    rows = raw[:,4:,:].reshape(-1,len(names),3,4)+raw[:,None,1:4,:]
    rows = basis[:,None].transpose(0,1,3,2) @ rows/scale[:,None,None,None]
    p = (rows @ points[None,:,:,None])[...,0]
    step = np.zeros((360,len(names)))
    step[1:] = np.linalg.norm(np.diff(p,axis=0),axis=-1)
    return {name:step[:,i] for i,name in enumerate(names)}


def timing(path,hero):
    source = path.with_suffix('.log').read_text(encoding='utf-8-sig')
    assert 'PASS Motion trace integrity' in source and 'PASS Motion skin rows' in source
    assert 'FAIL ' not in source and 'overflow=0 invalid=0' in source
    actions = []
    landings, sounds = set(), set()
    rebases, powers = set(), set()
    feet = np.full((360,2), np.nan)
    modes = np.full((360,2), -1)
    clips = [dict() for _ in range(360)]
    with path.open(encoding='utf-8-sig') as src:
        for e in csv.DictReader(src):
            frame = int(e['frame'])-24-361*hero
            actor, kind = int(e['actor']), e['kind']
            key, value = int(e['id']), float(e['value'])
            if kind=='plant' and actor==HERO:
                landings.add(frame)
            if kind=='voice' and key in (36,37,38,116):
                sounds.add(frame)
            elif kind in ('fx','gesture','voice'):
                actions.append((int(e['tick']),kind,actor,key,value))
            if actor != HERO:
                continue
            if kind == 'rebase':
                rebases.add(frame)
            if kind == 'gesture' and key == 2:
                powers.add(frame)
            if kind == 'pose':
                assert 0<=frame<360 and key//100==hero
                clips[frame][key%100] = value
            if kind == 'soleDelta':
                mode, leg = divmod(key, 2)
                assert 0<frame<360 and 0<=mode<=3 and 0<=value<10
                assert np.isnan(feet[frame,leg])
                modes[frame,leg] = mode
                feet[frame,leg] = value
    assert all(clips)
    if np.isfinite(feet).any():
        # Astral Step moves the whole rig on impact. Keep that frame in
        # its own row. Never exempt a planted foot on a normal stride.
        for jump in rebases:
            assert hero == 3 and jump in powers and jump == 87
            assert np.isfinite(feet[jump]).all() and min(feet[jump]) > 1.5
            modes[jump, :] = 4
        assert np.array_equal(modes[:,0]>=0,modes[:,1]>=0)
        assert (modes[:,0]>=0).sum()>245 and (modes==3).sum()>90
        assert np.nanmax(feet[modes==3])<.0001
    # A later ground contact should also move its footstep cue. Validate
    # that alignment here and compare all other clocks to the baseline.
    if not sounds or not sounds<=landings:
        raise ValueError(f'{path.name} bruits de pas sans contact {sorted(sounds-landings)}')
    return actions,feet,modes,clips,(landings,sounds)


def stats(folder,scene,hero):
    prefix = folder/f'H{hero}-Current'
    joints = local(prefix.with_suffix('.skin'),hero)
    events,world,mode,trace,footfalls = timing(prefix.with_suffix('.csv'),hero)
    hands = np.maximum(joints['hand.L'],joints['hand.R'])
    ankles = np.maximum(joints['foot.L'],joints['foot.R'])
    rows = {}
    def add(label,displacement,window):
        selected = np.full_like(displacement,np.nan)
        selected[window] = displacement[window]
        if np.isfinite(selected).any():
            at = np.unravel_index(np.nanargmax(selected), selected.shape)[0]
            peak = np.nanmax(selected)
            rows[label] = (int(at), 1000*peak, int(np.isfinite(selected).sum()))
    add('Chevilles',ankles,slice(1,None))
    add('Tête',joints['head'],slice(1,None))
    add('Poignets',hands,slice(1,None))
    for i,phase in enumerate(('En vol','Levée','Réception','Appui','Pas astral')):
        add(phase,world,mode==i)
    turn, power, skill = (124,200,314) if scene=='Actions' else (45,87,190)
    add('Demi-tour',world,slice(turn,turn+15))
    add('Départ du pouvoir',hands,slice(power,power+5))
    add('Départ de technique',hands,slice(skill,skill+5))
    if hero==2:
        # The Ranger has twice as many samples as the original clip.
        draw = [i for i,v in enumerate(trace) if 3 in v and 1<=v[3]<17]
        assert draw
        add('Carquois et corde',hands,draw)
    return events,rows,footfalls


def warnings(path):
    result = {}
    with path.open(encoding='utf-8-sig') as source:
        for e in csv.DictReader(source):
            if e['kind']=='warningRequest':
                at = int(e['tick'])
                assert at not in result
                result[at] = int(e['id']),int(e['actor']),float(e['value'])
    return result


def compare(old, new, prior, current, witness, scene, hero):
    """Keep every combat event. Explain any extra warning at the mixer gate."""
    if old==new:
        return
    def alerts(events):
        return {t for t,kind,_,key,_ in events if kind=='voice' and key==118}
    extra = alerts(new)-alerts(old)
    reduced = [e for e in new if not (e[0] in extra and e[1]=='voice' and e[3]==118)]
    if old!=reduced:
        mismatches = [(i,a,b) for i,(a,b) in enumerate(zip(old,new)) if a!=b]
        raise ValueError(f'{scene} H{hero} · événements différents, {len(old)} / {len(new)}, {mismatches[:3]}')
    before = warnings(prior)
    if not before and witness:
        # Some earlier captures predate the request meter. A new reading
        # can support the comparison only if the old mix is reproduced.
        measured = witness/f'H{hero}-Current.csv'
        recorded,_,_,_,footfalls = timing(measured,hero)
        assert recorded==old and footfalls==timing(prior,hero)[4]
        before = warnings(measured)
    after = warnings(current)
    assert before and after and {t:v[0] for t,v in before.items()}=={t:v[0] for t,v in after.items()}
    for tick in sorted(extra):
        cue, first, gate = before[tick]
        _, second, now = after[tick]
        if not (225<=cue<240 and gate<=0 and now<=0 and first>=13>second):
            raise ValueError(f'{scene} H{hero} · voix 118 inexpliquée au pas {tick}')
        print(f'{scene} H{hero} · alerte {cue} au pas {tick}, voix actives {first} → {second}, seuil 13')


# Fixed action windows at 60 Hz. The safety margin above the Windows
# reference allows for sub-frame sampling and platform float differences.
LIMIT_MM = {
    'Appui':.1, 'Chevilles':480, 'Tête':270, 'Poignets':620,
    'En vol':500, 'Levée':260, 'Réception':350, 'Demi-tour':500,
    'Départ du pouvoir':440, 'Départ de technique':440,
    'Carquois et corde':530,
}


def check_steps(rows, scene, hero):
    fast = hero==3 and scene=='Combat'
    required = set(LIMIT_MM)
    if hero!=2:
        required.remove('Carquois et corde')
    if fast:
        required.add('Pas astral')
    if required!=set(rows):
        raise ValueError(f'{scene} H{hero} · fenêtres différentes {sorted(required^set(rows))}')
    for name,(frame,mm,count) in rows.items():
        if name=='Pas astral':
            valid = fast and frame==87 and count==2 and 1800<mm<2000
        else:
            valid = count>0 and 0<=mm<LIMIT_MM[name]
        if not valid:
            raise ValueError(f'{scene} H{hero} · {name} à {frame}, {mm:.4f} mm en 1/60 s')


def measure(root, before, output, check, witness=None):
    table = []
    heard=old_heard=plants=old_plants=0
    for scene in ('Actions','Combat','Festin'):
        def take(name):
            log = (name/f'{scene}.log').read_text(encoding='utf-8-sig')
            path = Path(next(t[7:] for t in log.splitlines() if t.startswith('Output ')))
            assert path.is_dir() and (ROOT/'Local').resolve() in path.resolve().parents
            return path
        paths = [take(root)]
        if before is not None:
            paths.append(take(before))
            assert paths[0]!=paths[1]
        for hero in ([5] if scene=='Festin' else range(9)):
            events,rows,(contact,sound) = stats(paths[0],scene,hero)
            plants+=len(contact)
            heard+=len(sound)
            base = {}
            if before is not None:
                reference,base,(previous,cues) = stats(paths[1],scene,hero)
                old_plants+=len(previous)
                old_heard+=len(cues)
                name = f'H{hero}-Current.csv'
                sample = take(witness) if witness and (witness/f'{scene}.log').exists() else None
                compare(reference,events,paths[1]/name,paths[0]/name,sample,scene,hero)
            if check:
                check_steps(rows,scene,hero)
            for label,(frame,mm,n) in rows.items():
                prior = base.get(label)
                table.append([scene,hero,label,prior[0] if prior else '',
                              f'{prior[1]:.4f}' if prior else '',frame,f'{mm:.4f}',n])
    if before:
        print(f'Témoin · {old_heard} bruits de pas sur {old_plants} réceptions')
    print(f'Essai · {heard} bruits de pas sur {plants} réceptions, tous alignés')
    print('Distances maximales sur 1/60 s en mm')
    for label in dict.fromkeys(x[2] for x in table):
        items = [x for x in table if x[2]==label]
        new = max(items,key=lambda x:float(x[6]))
        old = max((float(x[4]) for x in items if x[4]),default=None)
        print(f'{label:24s} {old if old is not None else "":>9}  {new[6]:>9}  {new[0]} H{new[1]} à {new[5]}')
    if output:
        if (ROOT/'Local').resolve() not in output.resolve().parents:
            raise ValueError('Placer le relevé privé sous Local')
        with output.open('x',encoding='utf8',newline='') as stream:
            out = csv.writer(stream,delimiter='\t',lineterminator='\n')
            out.writerow('Prise Héros Mesure ImageAvant mmAvant ImageAprès mmAprès Comparaisons'.split())
            out.writerows(table)


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dossier',type=Path,help='Dossier privé qui contient Actions.log, Combat.log et Festin.log')
    parser.add_argument('--before',type=Path)
    parser.add_argument('--mixer-witness',type=Path,help='Ancienne cadence des pas avec trace du budget des sons')
    parser.add_argument('--tsv',type=Path)
    parser.add_argument('--check',action='store_true')
    args = parser.parse_args()
    measure(args.dossier,args.before,args.tsv,args.check,args.mixer_witness)
