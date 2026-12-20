"""Contrôler les 120 règles lues sur l'arme et proposées à la forge.
Les activations et limites en combat sont testées à part dans OmegaEquipment.
"""
import argparse
import csv
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Tools.Rulebook import HEROES

BOUNDS = (33, 26, 19, 13, 8, 4)


def amount(effect, points, fr):
    unit = '%' if effect < 5 else '' if effect < 7 else ' s'
    factor = 100 if effect < 5 else (20, 10, 1, 2, 2)[effect - 5]
    text = f'{factor * points / 100:g}'
    return ('+' if effect < 7 else '−') + (text.replace('.', ',') if fr else text) + unit


def verify(row, fr):
    hero, scale, code, points, tier = map(int, row[:5])
    step, title, first, second, last = map(float, row[5:10])
    compact = tuple(map(float, row[10:13]))
    name, span, condition, result, cap = row[13:]
    assert not any(c in ''.join(row) for c in '{}�')
    assert 0 <= hero < 9 and scale in (0, 2) and 0 <= code < 120
    assert 1 <= tier <= 5 and (points == BOUNDS[tier-1]-1 or (points == 0 and tier == 2))
    assert max(title, first, second) * 1.115 < step
    assert min(title, first, second) >= 16 and last >= 16
    # The smallest row has two lines inside a 32-unit target. Exercise
    # a sealed comparison, a proposed imprint and its forge summary.
    assert len(compact) == 3 and min(compact) >= 13.6
    power, technique = HEROES[hero][2+fr::2]
    gate, effect = divmod(code, 10)
    low = amount(effect, BOUNDS[tier], fr)
    high = amount(effect, BOUNDS[tier-1]-1, fr)
    assert span == f'T{tier}  {low} … {high}'
    if points:
        assert name.endswith('   ' + high)
        name = name.split('   ')[0]
    else:
        assert '   ' not in name
    expectations = (
        ('déjà subir la Brûlure', 'déjà subir le Givre', 'déjà porter la Marque', 'cible a moins de 40 %',
         'cible a au moins 80 %', '4 m ou moins', 'plus de 4 m', 'Vous avez du Bouclier',
         'Vous avez moins de 50 %', technique + ' est en cours ou en recharge',
         'élite ou un chef', 'Esquive est en recharge') if fr else
        ('already have Burn', 'already have Chill', 'already have Mark', 'target has less than 40%',
         'target has at least 80%', 'within 4 m', 'more than 4 m', 'You have Shield',
         'You have less than 50%', technique + ' is active or on Cooldown',
         'elite or a boss', 'Dodge is on Cooldown'))
    assert expectations[gate] in condition
    channels = (
        ('Dégâts d’arme', 'Autres dégâts', 'Dégâts critiques', 'Squelettes et Os', 'Brûlure, Saignement, Fusions',
         'Gain de Bouclier', 'Soin en PV', 'Recharge d’Esquive', technique, power) if fr else
        ('Weapon damage', 'Other damage', 'Critical Strike damage', 'Skeletons and Bones', 'Burn, Bleed, Fusions',
         'Gain Shield', 'Recover HP', 'Dodge Cooldown', technique + ' Cooldown', power + ' Cooldown'))
    assert channels[effect] in name
    meanings = (
        ('frappes et tirs d’arme', 'hors coups d’arme', 'coups critiques', 'Squelettes et des Os',
         'Brûlure, Saignement et Fusions', 'Bouclier sur un coup d’arme', 'PV sur un coup d’arme',
         'coup d’arme réduit la recharge restante') if fr else
        ('weapon swings and weapon shots', 'except weapon hits', 'a Critical Strike', 'Skeletons and Bones',
         'Burn, Bleed and Fusion', 'Shield on a weapon hit', 'HP on a weapon hit',
         'Weapon hits cut the remaining Cooldown'))
    assert meanings[min(effect, 7)] in result
    if effect == 3 and hero != 8:
        assert cap.startswith('Inactif.' if fr else 'Inactive.')
    elif effect < 5:
        assert cap.endswith('+65%')
        assert (('collecte d’Os' if fr else 'Bone pickups') in cap) == (hero == 8 and effect == 4)
    else:
        assert ('Recharge partagée 1,5 s' if fr else 'Shared Cooldown 1.5 s') in cap
        units = (('8 Bouclier', '4 PV', '0,5 s', '1 s', '1 s') if fr else
                 ('8 Shield', '4 HP', '0.5 s', '1 s', '1 s'))
        assert cap.endswith(units[effect-5])
    return (hero, scale, code, points, tier), (title, first, second, last, *compact)


def check(path, lang):
    seen = set()
    minima = (999.,) * 7
    with path.open(encoding='utf-8-sig') as f:
        for number, row in enumerate(csv.reader(f, delimiter='\t', quoting=csv.QUOTE_NONE), 1):
            try:
                key, sizes = verify(row, lang == 'fr')
                assert key not in seen
            except (AssertionError, ValueError) as e:
                raise ValueError(f'{path}, ligne {number}, {row}') from e
            seen.add(key)
            minima = tuple(map(min, minima, sizes))
    assert len(seen) == 9 * 2 * 120 * 6, len(seen)
    print(f'{lang} · {len(seen)} présentations, tailles minimales {minima}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('file', type=Path)
    parser.add_argument('--lang', choices=['fr', 'en'], required=True)
    options = parser.parse_args()
    check(options.file, options.lang)
