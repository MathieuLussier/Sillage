"""Contrat des neuf scènes éditables. Ordre immuable de flight::Pilots."""
from pathlib import Path

ART = Path(__file__).resolve().parent
SCENES = (
    'Knight00/Knight.blend', 'Dwarf01/Dwarf.blend', 'Ranger.blend',
    'Mage03/Mage03.blend', 'Paladin04/Paladin.blend', 'Ravager.blend',
    'Oracle06.blend', 'VeilReaper.blend', 'Necromancien08/Voile.blend',
)
PARTS = ('body', 'left', 'right', 'sword', 'guard')
# Des noms explicites protègent les nouveaux accessoires. Le décor de
# présentation (Cyclorama, Basalte) ne fait partie d'aucune armature.
GROUPS = {
    4: (('body4', 'Insignes'), ('left4',), ('right4',),
        ('Brassard.R', 'Gantelet.R', 'Marteau'), ('Brassard.L', 'Gantelet.L', 'Bouclier')),
    8: (('01 | Capuche • visage voilé', '02 | Tunique', '03 | Col et pèlerine',
         '04 | Bas de robe • déchirures', '04b | Tombé du dos', '06 | Ceinturon • boucle',
         '07 | Talisman 1', '07 | Talisman 2', '08 | Fiole • ciguë', '08 | Fiole • cendre'),
        ('05 | Botte.L',), ('05 | Botte.R',),
        ('13 | Manche.R', '14 | Gant.R', '10 | Sceptre • racine bifide', '11 | Crâne • feu follet', '12 | Lueurs'),
        ('13 | Manche.L', '14 | Gant.L')),
}
STUDIO = {2: {'Cyclorama'}, 8: {'Basalte'}}
ARCHIVE = {1: {'Source.hero1.'+s for s in ('attack','cast','hit','run','skill','walk')}}
CONTACTS = {'attack': (9,), 'cast': (13,), 'skill': (11,)}
AXES = {'attack': (9,21), 'cast': tuple(range(1,61,10)),
        'cast.carnage': tuple(1+i*7.5 for i in range(8)), 'skill': (11,)}

def groups(index):
    return GROUPS.get(index, tuple((part+str(index),) for part in PARTS))

def frames(index):
    spans = {'idle':90, 'walk':32, 'run':20, 'attack':20, 'cast':30, 'skill':25,
             'dodge':15, 'hit':12, 'guard':20, 'death':30, 'rise':30}
    if index == 5:
        spans.update({'attack':32, 'cast':60, 'cast.carnage':60})
    return spans

def sample_count(index, action):
    # Le Ranger serre l'encoche entre deux images. Le huitième rythme
    # du Ravager pose les coups pairs exactement à la demi-image.
    step = 2 if action=='cast.carnage' or (index==2 and action=='attack') else 1
    return 1+frames(index)[action]*step

def stride(index):
    if index == 8:
        return dict(feet=['foot.L','foot.R'], stride_walk=1.04, stride_run=1.40)
    k = .82 if index == 1 else 1.
    return dict(feet=['foot.L','foot.R'], stride_walk=1.06*k, stride_run=1.48*k)
