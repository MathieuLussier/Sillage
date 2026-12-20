"""Relire les valeurs réellement présentées par les Chroniques et l’inventaire."""
import argparse
import csv
import re
from collections import Counter
from pathlib import Path

from CardText import norm, TOTALS
from HeroPortraits import compact
from Tools.Rulebook import HELD


def read(path):
    with path.open(encoding='utf-8-sig') as f:
        yield from csv.reader(f, delimiter='\t', quoting=csv.QUOTE_NONE)


def quantities(sentence):
    # Compare within the same field. A clause may move in translation, but
    # never exchange numbers with a different trigger, rank or preview.
    text = (sentence.replace(',', '.').replace('−', '-')
            .replace('Target below half HP', 'Target below 50% HP')
            .replace('Every third ', 'Every 3 ').replace(' extra seconds', ' s'))
    return sorted(re.findall(r'([+\-]?\d+(?:\.\d+)?)\s*(m/s\b|m\b|s\b|%)?', text))


def bilingual(folder, other):
    assert not folder.samefile(other)
    tables = (
        # stable identifiers, underline mask or eligibility, text columns, number of distinct rows
        ('CardText', (0, 1, 2, 3, 8), (10, 11, 12, 14), 3924),
        ('Records', (0, 1, 2, 3, 6, 7), (9, 11), 4572),
        ('CardTerms', (0, 1, 2, 3), (5, 6), 3222 + 9),
        ('SchoolText', (0, 1, 2, 3, 4, 10, 11), (9,), 2214),
    )
    for name, keys, columns, distinct in tables:
        kept = set()
        left, right = (read(f / (name + '.tsv')) for f in (folder, other))
        for line, (a, b) in enumerate(zip(left, right, strict=True), 1):
            identifier = tuple(a[i] for i in keys)
            target = tuple(b[i] for i in keys)
            assert identifier == target, (name, line, identifier, target)
            kept.add(identifier)
            for i in columns:
                assert quantities(a[i]) == quantities(b[i]), (name, identifier, i, a[i], b[i])
        assert len(kept) == distinct, (name, len(kept), distinct)
        print('PASS', name, distinct, 'distinct rows with equal references, values and units')

def verify(root, lang):
    direct = {}
    for row in read(root / 'CardText.tsv'):
        h, card, rank, scale = map(int, row[:4])
        # CardText.py independently controls all starting descriptions.
        direct[h, card, rank, scale] = (
            *map(norm, (row[9], row[12], row[13], row[14].split('→')[-1])), int(row[8]))
    assert len(direct) == 3924
    expected = {(False, h, card, rank, scale) for h, card, rank, scale in direct if card < 60}
    expected |= {(True, h, card, rank, scale) for h, card, rank, scale in direct if rank == (3 if card < 72 else 1)}
    assert len(expected) == 4572
    held = {name: (fr if lang == 'fr' else en) for name, en, fr in HELD}
    sizes = Counter()
    allowed = {}
    errors = []
    for row in read(root / 'Records.tsv'):
        h, card, rank, scale, height = map(int, row[:5])
        pts = float(row[5])
        mask, available = map(int, row[6:8])
        inventory = available < 0
        key = inventory, h, card, rank, scale
        assert key in expected, ('extra or repeated record', key)
        expected.remove(key)
        ref = h, card, rank, scale
        name, text, metric, amount, bits = direct[ref]
        if inventory:
            # Vigor reports the total instead of the latest increase. Held
            # cards never promise to repeat a one-time gain. The full kit
            # also has Dragon Blood, unlike the neutral level-up fixture.
            if card in (47, 54, 72):
                name_en = {47: 'Vigor', 54: 'Sunbreak', 72: 'Deep Reserve'}[card]
                text = held[name_en].format(n=TOTALS[card][rank-1] if card < 60 else 0)
            if card == 45 and h == 4:
                text = text.replace('3 s', '6 s')
        else:
            assert 0 <= available <= 8, ('unspecified gate', h, card, available)
            if card in (26, 44, 46, 54):
                assert available == 2 or (h == 4 and available == 0)
            if card in (0, 1, 15, 55):
                assert available == int(h not in (2, 3, 6, 8))
            if card == 29 and h == 8:
                assert available == 1
            if card == 59:
                assert available == (0 if h == 3 else 8)
            assert allowed.setdefault((h, card), available) == available
        values = *map(norm, row[8:]), mask
        target = name, text, metric, amount, bits
        if values != target:
            errors.append((key, 'values', values, target))
        sizes[inventory, pts] += 1
        if not 1 <= height <= 6 or pts < 18 or pts*((height-1)*1.22+.64) > (158 if inventory else 121) + .01:
            errors.append((key, 'layout', height, pts, text))
    for message in errors[:8]:
        print('ERROR', message)
    assert not expected, ('missing', len(expected), list(expected)[:5])
    print('Records, inventory and sizes', sorted(sizes.items()))
    assert not errors, len(errors)
    print('Starting hand gates', sorted(Counter(allowed.values()).items()))
    assert len(allowed) == 540 and allowed[8, 29] == 1 and allowed[8, 25] == 0
    assert all(allowed[h, 0] == 1 for h in (0, 1, 4, 5, 7))
    assert all(allowed[h, 0] == 0 for h in (2, 3, 6, 8))
    for name, x, y, w in (('inventory', 614, 110, 78), ('collection', 976, 121, 64)):
        stats = [compact(root / f'{name}-{h}.png', h, x, y, w) for h in range(9)]
        print(name, '9 portraits · maximum', round(max(a for a, _ in stats), 2),
              '· margin', round(min(b for _, b in stats), 2))
    print('PASS', lang, '1620 common ranks and 666 inventory items at two sizes, 540 starting eligibility flags')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('root', type=Path)
    parser.add_argument('--lang', choices=('fr', 'en'), required=True)
    parser.add_argument('--counterpart', type=Path, help='folder from the other language')
    args = parser.parse_args()
    verify(args.root, args.lang)
    if args.counterpart:
        bilingual(args.root, args.counterpart)
