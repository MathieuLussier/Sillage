"""Audit du texte soumis à la caméra Unreal, en taille normale et agrandie."""
import argparse
from collections import Counter
import csv
from functools import lru_cache
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Tools.Rulebook import ARTS, COMMON, HEROES, TOOLS, WORDS, render, spellings

BITS = {w[0]: 1 << i for i, w in enumerate(WORDS)}


# Ranks.inl is exercised in combat by OmegaCommon. Rebuild the hand from
# its literal totals independently of the UI's rankEffect/rankLine.
ranks = (Path(__file__).resolve().parents[1] / 'Source/Sillage/Ranks.inl').read_text(encoding='utf-8-sig')
TOTALS = [tuple(map(int, row)) for row in re.findall(r'\{(\d+),(\d+),(\d+)\}', ranks)]
assert len(TOTALS) == len(COMMON) == 60


# Independent phrase scanner for all inflections. Match native abilities
# first, leaving no spurious element when a word belongs to a proper name.
@lru_cache(maxsize=18)
def phrases(hero, fr):
    singles = spellings()
    terms = {name: BITS[tag] for name, tag in singles.items()}
    terms.update({entry[1+fr].lower(): BITS[entry[0]] for entry in WORDS})
    terms['coups critiques' if fr else 'critical strikes'] = BITS['Precision']
    terms['tirs secondaires' if fr else 'secondary shots'] = BITS['ExtraSign']
    for base, symbol in ((2, 'Spell'), (4, 'TechniqueSign')):
        terms[HEROES[hero][base+fr].lower()] = BITS[symbol]
    alternatives = '|'.join(re.escape(text) for text in sorted(terms, key=len, reverse=True))
    pattern = re.compile(r'(?<![\w-])(?:'+alternatives+r')(?![\w-])')
    return pattern, terms


def expected_mask(hero, card, fr, description):
    pattern, terms = phrases(hero, fr)
    total = 0
    for found in pattern.finditer(description.lower()):
        total |= terms[found[0]]
    if 60 <= card < 72:
        action = ARTS[12*hero+card-60][4][0]
        total |= {'D': BITS['Roll'], 'P': BITS['Spell'], 'S': BITS['TechniqueSign']}.get(action, 0)
    elif 25 <= card <= 34 or card == 56:
        total |= BITS['Spell'] | BITS['FocusSign']
    elif card in (24, 73):
        total |= BITS['Spell']
    return total


def common_effect(rule, hero, card, rank, french):
    desc = rule[2+french]
    if card == 25 and hero == 8:
        desc = ('Augmentez la portée des Squelettes et le rayon des explosions d’Ossuaire de {n} %.'
                if french else 'Increase Skeleton attack range and the blast radius of Ossuary by {n}%.')
    power = HEROES[hero][2+french]
    if french and power[0] in 'AEIOUYÂÀÉÈÊÎÔŒ':
        desc = desc.replace('de {power}', 'd’{power}')
    if card >= 72:
        return desc.format(power=power), None
    raw = TOTALS[card][rank-1]
    prev = TOTALS[card][rank-2] if rank > 1 else 0
    divisor = 100 if card in (8, 21) else 10 if card in (6, 23, 24, 34) else 1
    number = raw / divisor if card != 45 else raw * (55 if hero == 4 else 27) / 100
    base = f'{number:g}'
    if french:
        base = base.replace('.', ',')
    # OfferTrial places the aura beside 46 and 47, never with a rank of 5.
    desc = desc.format(power=power, n=base, burn=6 if hero == 4 and card == 5 else 3,
                       gain=raw-prev, aura=base, radius=4 if hero == 4 else '3,5' if french else '3.5')
    if raw == 1:
        for plural, singular in (('1 shots', '1 shot'), ('1 projectiles', '1 projectile'),
                                 ('1 more enemies', '1 more enemy'), ('1 distinct enemies', '1 distinct enemy'),
                                 ('1 ennemis de plus', '1 ennemi de plus'), ('1 ennemis distincts', '1 ennemi distinct')):
            desc = desc.replace(plural, singular)
    return desc, base

def family(hero, card):
    if 60 <= card < 72:
        return ARTS[12*hero+card-60]
    return COMMON[card] if card < 60 else TOOLS[card-72]


def copy_for_rank(h, card, rank, fr):
    rule = family(h, card)
    if not 60 <= card < 72:
        return common_effect(rule, h, card, rank, fr)
    quantity = rule[2].split(',')[rank-1]
    text = render(rule[6+fr], h, fr).replace('{n}', quantity)
    if h == 8 and quantity == '1':
        text = text.replace("1 Squelettes", "1 Squelette").replace("1 Skeletons", "1 Skeleton")
    return text, None


def check_rule_pairs():
    # Detect collisions with an ability name before a build. For example,
    # a generic French fan of shots can be read as the Ranger's technique.
    count = 0
    for h, names in enumerate(HEROES):
        for card in range(74):
            for rank in range(1, 4 if card < 72 else 2):
                texts = [copy_for_rank(h, card, rank, fr)[0] for fr in (0, 1)]
                masks = [expected_mask(h, card, fr, text) for fr, text in enumerate(texts)]
                if masks[0] != masks[1]:
                    changed = [name for name, bit in BITS.items() if (masks[0] ^ masks[1]) & bit]
                    raise ValueError((names[0], card, rank, changed, texts))
                count += 1
    assert count == 1962
    print('PASS', count, 'pairs of ranks, same glossary terms before layout')


def norm(value):
    return ' '.join(value.split())


def check_terms(path, fr, variants):
    rows = {}
    names = {1 << i: word[1+fr] for i, word in enumerate(WORDS)}
    scales = set()
    changed = Counter()
    with path.open(encoding='utf-8-sig') as handle:
        for fields in csv.reader(handle, delimiter='\t', quoting=csv.QUOTE_NONE):
            hero, card, rank, index = map(int, fields[:4])
            label, before, after = fields[4:]
            if card == -1:
                assert index == 0, ('false positive in a name', fields)
                scales.add(hero)
                assert '11 m' in before and ('15 m' if hero == 3 else '11 m') in after, fields
                continue
            uid = hero, card, rank
            assert before and after and not re.search(r'[@{}]|�', before+after), fields
            assert index in names and label == names[index], ('wrong name', fields)
            assert variants[uid][1] & index, ('unrequested', fields)
            assert rows.setdefault((*uid, index), (before, after)) == (before, after), ('repeat', fields)
            if before != after:
                changed[label] += 1
            if index == BITS['Guard']:
                assert '60' in before, fields
                assert ('70' if card == 72 else '60') in after, fields
            elif index == BITS['Spell']:
                assert HEROES[hero][2+fr] in before and HEROES[hero][2+fr] in after, fields
            elif index == BITS['TechniqueSign']:
                assert HEROES[hero][4+fr] in before and HEROES[hero][4+fr] in after, fields
    assert scales == set(range(9))
    required = {(*uid, k) for uid, (_, mask) in variants.items() for k in names if mask & k}
    assert required == set(rows), ('missing definitions', sorted(required - set(rows))[:10])
    assert changed[names[BITS['Guard']]] == 9
    print(f'PASS {len(rows)} glossary previews, changes by keyword', dict(changed))

def check_lines(path, expected, fr):
    # These rows come from the same UE font, wrapping and final scale used
    # to render a hand and the four tiles in the class guide.
    seen, sizes = set(), Counter()
    errors = []
    with path.open(encoding='utf-8-sig') as handle:
        for fields in csv.reader(handle, delimiter='\t', quoting=csv.QUOTE_NONE):
            h, card, rank, scale, book = map(int, fields[:5])
            size = float(fields[5])
            lines = fields[6:]
            key = h, card, rank, scale
            text, rows, points = expected[key]
            assert book in (0, 1) and (not book or 60 <= card < 72), fields
            assert norm(' '.join(lines)) == text and all(lines), ('lost text', fields)
            if book:
                sizes[size] += 1
                if len(lines) > 3 or size < 18 or size*((len(lines)-1)*1.22+.64) > 69.01:
                    errors.append(('book size', fields))
            else:
                assert (len(lines), size) == (rows, points), ('draft size', fields)
            for term in (HEROES[h][2+fr], HEROES[h][4+fr]):
                if term in text and not any(term in l for l in lines):
                    errors.append(('split title', term, fields))
            for left, right in zip(lines, lines[1:]):
                if (left[-1].isdigit() and right[0].isalpha() or
                        re.search(r'[%\d]$', left) and re.match(r'(?:m/s|s|m|PV|HP|%)(?:[.,;:!?)]|\s|$)', right) or
                        left.endswith('%') and re.match(r'de PV\b', right) or
                        left.endswith(' de') and re.match(r'PV\b', right) or
                        re.search(r'\bCritical$', left) and re.match(r'Strikes?\b', right) or
                        re.search(r'\bCoups?$', left) and re.match(r'critiques?\b', right)):
                    errors.append(('orphaned unit', fields))
            if len(lines) > 1 and (len(lines[-1].split()) == 1 or
                    re.fullmatch(r'\S+ (?:s|m|m/s|HP|PV|%)[.,]?', lines[-1])):
                errors.append(('isolated ending', fields))
            seen.add((*key, book))
    assert seen == {(*key, b) for key in expected for b in range(1 + int(60 <= key[1] < 72))}
    for e in errors[:10]:
        print('ERROR', e)
    assert not errors, len(errors)
    print('PASS', len(seen), 'draft and book layouts, book points', dict(sizes))


def check_log(path, lang, reference=None, counterpart=None):
    # A filler repeats the first art to complete each 218-card sequence.
    expected = Counter((hero, card, rank, scale)
                       for hero in range(9) for scale in (0, 2)
                       for card in range(74) for rank in range(1, 4 if card < 72 else 2))
    versions, layouts = {}, {}
    texts = {}
    tags = Counter()
    sizes = []
    fr = int(lang == 'fr')
    for h in range(9):
        for scale in (0, 2):
            expected[h, 60, 1, scale] += 1
    if reference:
        assert not fr
        with reference.open(encoding='utf-8-sig') as src:
            for fields in csv.DictReader(src, delimiter='\t'):
                uid = tuple(int(fields[k]) for k in ('Héros', 'ID', 'Rang'))
                texts[uid] = tuple(norm(fields[k]) for k in
                                    ('Nom après', 'Condition après', 'Déclencheur après',
                                     'Texte en main après', 'Mesure après', 'Valeur après'))
        assert len(texts) == 1962
    other = {}
    if counterpart:
        assert not counterpart.samefile(path)
        with counterpart.open(encoding='utf-8-sig') as src:
            for line in csv.reader(src, delimiter='\t', quoting=csv.QUOTE_NONE):
                other[tuple(map(int, line[:4]))] = int(line[8]), line[12]
        assert len(other) == 2*1962
    errors = []
    with path.open(encoding='utf-8-sig') as src:
        for line in csv.reader(src, delimiter='\t', quoting=csv.QUOTE_NONE):
            h, card, rank, scale, rows = map(int, line[:5])
            size, room, header = map(float, line[5:8])
            mask = int(line[8])
            label, condition, trigger, effect, metric, value = content = tuple(map(norm, line[9:]))
            art = 60 <= card < 72
            uid = h, card, rank
            key = *uid, scale
            expected[key] -= 1
            names = HEROES[h]
            rule = family(h, card)

            def verify(ok, problem):
                if not ok:
                    errors.append((key, problem))

            if counterpart:
                other_mask, translation = other[key]
                different = [w[0] for i,w in enumerate(WORDS) if (other_mask ^ mask) & 1 << i]
                verify(not different, ('different terms', different, translation, effect))
            scanned = expected_mask(h, card, fr, effect)
            verify(mask == scanned, ('all terms', mask, scanned, label, effect))
            verify(label == rule[fr], ('name', label, rule[fr]))
            verify(not re.search(r'[@{}]|\bundefined\b|\bnan\b|�', ' '.join(content)), content)
            verify(trigger and metric and value and effect, ('missing', content))
            verify(header >= 17, ('trigger', header, condition, trigger))
            verify(size >= (21 if scale else 20) and size*((rows-1)*1.22+.64) <= room+.01,
                   ('height', size, rows, room, effect))
            sizes.append((size, header, key, trigger))
            layouts[key] = effect, rows, size
            if uid in versions:
                verify(versions[uid] == (content, mask), 'text or term changes with scale')
            versions[uid] = (content, mask)
            if texts:
                verify(texts[uid] == content, ('catalogue', texts[uid], content))
            text, total = copy_for_rank(h, card, rank, fr)
            verify(norm(text) == effect, ('art' if art else 'common', text, effect))
            if total is not None:
                shown = re.findall(r'[0-9]+(?:[.,][0-9]+)?', value)
                verify(shown and shown[-1] == total, ('metric', value, total))
            unnamed = effect
            for title, rune in ((names[2+fr], 'Spell'), (names[4+fr], 'TechniqueSign')):
                if re.search(r'(?<!\w)'+re.escape(title)+r'(?!\w)', effect):
                    tags[rune] += 1
                    unnamed = unnamed.replace(title, "")
                    verify(mask & BITS[rune], ('ability missing', title, effect))
            for rune, word in [('StormBolt', r'Lightning|Foudre'),
                               ('Brand', r'Mark|Marque|Marked|Marqué[e]?s?'),
                               ('Flame', r'Burn|Burning|Brûlure|en feu'),
                               ('Frost', r'Chill|Chilled|Givre|Givré[e]?s?'),
                               ('Roll', r'Dodge|Esquive|Esquivez'),
                               ('HasteSign', r'Haste|Hâte'),
                               ('ShrineSign', r'Shrines?|Autels?'),
                               ('LifestealSign', r'Lifesteal|Vol de vie'),
                               ('Precision', r'Critical Strikes?|Coups? critiques?'),
                               ('BoneSign', r'Bones?|Os'), ('BleedSign', 'Bleed|Saignement'),
                               ('Guard', 'Shield|Bouclier'), ('Recovery', 'Cooldown|recharge'),
                               ('LegionSign', 'Skeletons?|Squelettes?'), ('OverhealSign', 'Overheal|Sursoin')]:
                if re.search(r'\b(?:'+word+r')\b', unnamed, re.I):
                    tags[rune] += 1
                    verify(mask & BITS[rune], ('term missing', rune, effect))
    assert not any(expected.values()), ('coverage', [(i, n) for i, n in expected.items() if n][:12])
    assert len(versions) == 1962
    for scale in (0, 2):
        subset = [x for x in sizes if x[2][3] == scale]
        print(lang, scale, 'body', sorted(Counter(x[0] for x in subset).items()),
              'narrowest cues', sorted(subset, key=lambda x: x[1])[:3])
    for error in errors[:15]:
        print('ERROR', error)
    assert not errors, len(errors)
    check_lines(path.with_name("CardLines.tsv"), layouts, fr)
    check_terms(path.with_name("CardTerms.tsv"), fr, versions)
    print('PASS', lang, '1962 variants x 2, full masks, explicit references', dict(tags))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('--lang', choices=('en', 'fr'), required=True)
    parser.add_argument('--reference', type=Path)
    parser.add_argument('--counterpart', type=Path, help='CardText.tsv from a tour in the other language')
    args = parser.parse_args()
    check_log(args.log, args.lang, args.reference, args.counterpart)
