"""Contrôle des trois livres à partir des lignes réellement dessinées par Unreal."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from Tools.Rulebook import HEROES, WORDS

KEY = {row[0]: 1 << index for index, row in enumerate(WORDS)}

DECK = (ROOT/'Source/Sillage/SchoolDeck.inl').read_text(encoding='utf-8-sig')
HEADER = (ROOT/'Source/Sillage/Flight.h').read_text(encoding='utf-8-sig')
NAMES = re.findall(r'\w+', HEADER.split('namespace SchoolRule {')[1].split(
    'enum Id : uint8_t {')[1].split(', Count')[0])
CARDS = re.findall(r'\{"([^"]+)","([^"]+)"\}', DECK)
ROWS = [re.findall(r'\w+', line) for line in re.findall(
    r'^        \{([a-zA-Z, ]+)\},$', DECK, re.M)]
assert len(ROWS) == len(set(map(tuple, ROWS))) == 54
assert len(NAMES) == 21 and len(CARDS) == 42
assert [name.replace(' ', '') for name, _ in CARDS[:21]] == NAMES
assert all(len(set(row)) == len(row) == 7 and set(row) <= set(NAMES) for row in ROWS)
AREA = {1, 2, 3, 5, 7, 8, 12, 13, 14, 15, 16, 17, 19}


def amount(rule, event, depth):
    units = (2, 3, 5, 5, 3, 5, 5)[depth] - (event == 0) + (event >= 4)
    return units * {4: .25, 9: .12, 10: .25, 11: .2, 15: .1, 20: .15}.get(rule, 1)


def decimal(n, french):
    text = f'{n:g}'
    return text.replace('.', ',') if french else text


def context(hero, book, node, french):
    event = 2*(node % 3) + book-1
    power, skill = HEROES[hero][2+french::2]
    path = [NAMES.index(value) for value in ROWS[6*hero+event]]
    return event, power, skill, path


def rule_text(hero, book, node, french):
    event, power, skill, path = context(hero, book, node, french)
    depth = node//3
    rule = path[depth]
    trigger = (('Coup critique d’arme', 'Chaque 6e élimination', 'Esquive', 'Coup subi')
               if french else ('Weapon Critical Strike', 'Every 6th kill', 'Dodge', 'When hit'))
    trigger = (*trigger, power, skill)[event]
    if rule in AREA:
        where = (('autour de la cible', 'autour de la victime', 'autour de vous')
                 if french else ('around the target', 'around the slain enemy', 'around you'))
        trigger += ' · ' + where[min(event, 2)]
    text = CARDS[rule+21*french][1]
    for key, action in (('{power}', power), ('{technique}', skill)):
        if french and action[0] in 'AEIOUYÂÀÉÈÊÎÔŒ':
            text = text.replace('de '+key, 'd’'+key)
        text = text.replace(key, action)
    return trigger+'   •   '+text.format(n=decimal(amount(rule, event, depth), french))


def outcome(hero, book, node, french):
    """Independent oracle for a trigger at 40% HP, 4 Shield and three targets."""
    event, power, skill, path = context(hero, book, node, french)
    damage = shield = heal = haste = pull = push = raised = dodge = primary = technique = 0
    marked = [1 if hero in (2, 7) else 0, 0, 0]
    burning = [1 if hero == 4 else 0, 0, 0]
    chilled = [0]*3
    distance = (.75, 2.5, 4.5)
    # None of the targets straddle a boundary, even with their 0.38 m bodies.
    for depth in (0, 1 if node < 12 else 4, node//3):
        rule = path[depth]
        n = amount(rule, event, depth)
        near = [i for i, d in enumerate(distance) if d <= n]
        if rule in (0, 8, 16, 18):
            shield += n
        if rule in (1, 5):
            for i in near:
                burning[i] = max(3, burning[i])
        if rule in (2, 17):
            for i in near:
                marked[i] = 3
        if rule in (3, 8):
            for i in near:
                chilled[i] = 2
        if rule in (4, 20):
            primary += n
        if rule == 6:
            heal += n
        if rule == 7:
            pull += len(near)
        if rule == 9:
            dodge += n
        if rule in (10, 20):
            technique += n
        if rule == 11:
            haste = max(n, haste)
        if rule == 12:
            for i in near:
                if burning[i]:
                    burning[i] = 6
                    heal += 1
        if rule == 13:
            push += len(near)
            damage += sum(42 if marked[i] else 28 for i in near)
        if rule == 14:
            damage += 54*sum(marked[i] > 0 for i in near)
        if rule == 15:
            raised += 1
        if rule == 16:
            damage += 2*(shield+4)
        if rule == 17:
            dodge += .5
        if rule == 18:
            haste = max(haste, 1)
        if rule == 19:
            damage += 18*n
    values = []
    if damage:
        values.append(f'{damage} '+('dégâts' if french else 'damage'))
    if shield:
        values.append(f'+{shield} '+('Bouclier' if french else 'Shield'))
    if heal:
        values.append(f'+{heal} '+('PV' if french else 'HP'))
    if haste:
        values.append(('Hâte ' if french else 'Haste ')+decimal(haste, french)+' s')
    for en, fr, count in (('Pull', 'Attraction', pull), ('Knockback', 'Recul', push),
                          ('Mark', 'Marque', sum(x > 1 for x in marked)),
                          ('Chill', 'Givre', sum(x > 0 for x in chilled)),
                          ('Burn', 'Brûlure', sum(x > 1 for x in burning)),
                         ):
        if count:
            target = ' cible' if french else ' target'
            values.append((fr+' sur ' if french else en+' on ')+str(count)+target+('s' if count > 1 else ''))
    if raised:
        values.append(f'+{raised} '+('Squelette' if french else 'Skeleton'))
    for action, cut in (('Esquive' if french else 'Dodge', dodge), (power, primary), (skill, technique)):
        if cut:
            values.append(action+' −'+decimal(cut, french)+' s')
    return ' • '.join(values)


def audit(path, french, catalogue=None):
    entries = {}
    sizes = Counter()
    errors = []
    with path.open(encoding='utf-8-sig') as f:
        for row in csv.reader(f, delimiter='\t', quoting=csv.QUOTE_NONE):
            hero, book, node, part, size = key = tuple(map(int, row[:5]))
            actual, fit, height, widest = map(float, row[5:9])
            text, underlined, accessible, *lines = row[9:]
            underlined, accessible = int(underlined), int(accessible)
            assert 0 <= underlined <= accessible < 1 << len(WORDS) and underlined & accessible == underlined, (key, text, underlined, accessible)
            if hero == 8 and book == 0 and node == 4:  # Night March, including the possessive in English.
                assert underlined == KEY['Roll'] | KEY['LegionSign'], (key, text, underlined)
            if book and part != 2:
                event = 2*(node % 3) + book-1
                wanted = ('Precision', None, 'Roll', None, 'Spell', 'TechniqueSign')[event]
                if wanted:
                    assert underlined & KEY[wanted], (key, wanted, text, underlined)
            assert key not in entries, key
            assert text and '{' not in text and '}' not in text and lines, (key, row)
            assert text.split() == ' '.join(lines).split(), (key, text, lines)
            entries[key] = text
            sizes[actual] += 1
            if ((len(lines)-1)*1.22+.64)*actual > height+.01 or widest > fit+.1 or actual < 16:
                errors.append(('size', key, actual, fit, widest, text, lines))
            if book:
                expected = (outcome if part == 2 else rule_text)(hero, book, node, french)
                if text != expected:
                    errors.append(('rule', key, text, expected))
    print(f'Schools {len(entries)} layouts, sizes {sorted(sizes.items())}')
    for error in errors[:12]:
        print(error)
    assert not errors, len(errors)
    for hero in range(9):
        for book in range(3):
            for node in range(21):
                leaf = node in (*range(6, 12), *range(15, 21))
                primary = entries[hero, book, node, 0, 0]
                for size in (0, 2):
                    assert entries[hero, book, node, 0, size] == primary
                    if leaf:
                        assert entries[hero, book, node, 1, size] == primary
                        if book:
                            other = node+3 if node in (6, 7, 8, 15, 16, 17) else node-3
                            assert entries[hero, book, node, 2, size] != entries[hero, book, other, 2, size]
    assert len(entries) == 2214
    if catalogue:
        assert not french, 'The catalogue uses English display values'
        with catalogue.open(encoding='utf-8-sig') as f:
            rows = {(int(r[1]), int(r[2])): r[4] for r in csv.reader(
                f, delimiter='\t', quoting=csv.QUOTE_NONE) if r[0] == 'Talents'}
        assert len(rows) == 567
        for (hero, index), rule in rows.items():
            actual = entries[hero, index//21, index % 21, 0, 0]
            assert rule == actual, (hero, index, rule, actual)
        print('PASS 567 rules in the private catalogue match the English client')
    print('PASS 567 talents, 324 endings and 216 advanced outcomes at both sizes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('tsv', type=Path)
    parser.add_argument('--lang', choices=('fr', 'en'), required=True)
    parser.add_argument('--catalogue', type=Path)
    args = parser.parse_args()
    audit(args.tsv, args.lang == 'fr', args.catalogue)
