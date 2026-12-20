"""Compare the centre of the three offers to the same art in the class book."""
import argparse
from functools import lru_cache
from pathlib import Path
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from Tools.Rulebook import ARTS, CALLS, COMMON, MOTIFS, OATHS, PASSIVES, PATHS, TOOLS

SYMBOL = {name: symbol for symbol, rows in MOTIFS.items() for row in rows for name in row.split('|')}


@lru_cache(maxsize=6)
def capture(path):
    with Image.open(path) as img:
        return np.asarray(img.convert('RGB'))


def centre(path, x, y, radius):
    # UI coordinates are based on a centred 1600 x 900 canvas.
    image = capture(path)
    height, width = image.shape[:2]
    scale = min(width/1600, height/900)
    v, u = np.mgrid[-1.08:1.08:41j, -1.08:1.08:41j]
    cx = width/2 + (x-800+radius*u)*scale
    cy = height/2 + (y-450+radius*v)*scale
    pixel = image[cy.astype(int), cx.astype(int)].max(axis=-1).astype(float)
    # Ignore colour changes due to rarity. Exclude the outer frame and labels.
    stroke = np.clip((pixel-90)/128, 0, 1) * (v*v+u*u <= 1.10)
    assert 45 < stroke.sum() < 1150, (path, x, y, stroke.sum())
    # A single pixel at 720p corresponds to about one sample in this grid.
    # Average a 3x3 neighbourhood to compare equal shapes at two native sizes.
    patch = np.lib.stride_tricks.sliding_window_view(stroke, (3, 3)).mean(axis=(-2, -1))
    return patch / np.linalg.norm(patch)


def in_hand(path, slot):
    return centre(path, 164+470*slot, 198, 21)


def inspect(root, guide):
    cards = {}
    def record(path, slot, row):
        symbol = SYMBOL[row[0]]
        if symbol == 'WeaponSign':
            return in_hand(path, slot)
        current = in_hand(path, slot)
        cards.setdefault(symbol, []).append((path.stem, slot, current))
        return current

    for i, row in enumerate(COMMON):
        record(root/f'common-{i//3:02d}.png', i % 3, row)
    for i, row in enumerate(OATHS[1:]):
        record(root/f'oath-{i//3}.png', i % 3, row)
    pairs = []
    held = []
    for hero in range(9):
        library = centre(root/f'collection-{hero}.png', 1294, 397, .62*43)
        original = in_hand(root/'common-08.png', 1)
        held.append((float((library*original).sum()), hero, COMMON[25][0]))
        for i in range(12):
            name = f'offer-art-{hero}-{i//3}' if i >= 3 else f'rules-{hero}-0'
            art = ARTS[hero*12+i]
            icon = record(root/f'{name}.png', i % 3, art)
            if i == hero:
                bag = centre(root/f'inventory-{hero}.png', 1294, 397, .62*43)
                held.append((float((bag*icon).sum()), hero, art[0]))
            if guide is not None:
                suffix = ('', '-b', '-c')[i//4]
                book = centre(guide/f'artbook{hero:02d}{suffix}.png',
                              148 + 727*(i % 2), 289 + 279*((i % 4)//2), .62*31)
                pairs.append((float((book*icon).sum()), hero, i, art[0]))
        for i, row in enumerate(TOOLS):
            record(root/f'reserve-{hero}.png', i, row)
        for hand in range(8 if hero == 8 else 4):
            for slot in range(3):
                if hand >= 4:
                    row = PASSIVES[(hand-4)*3+slot]
                else:
                    pool = CALLS if hand < 2 else PATHS
                    row = pool[hero*4+hand % 2+slot]
                record(root/f'variant-{hero}-{hand}.png', slot, row)

    scores = []
    for key, group in cards.items():
        if len(group) < 2:
            continue
        template = np.mean([icon for _, _, icon in group], axis=0)
        template /= np.linalg.norm(template)
        for shot, slot, image in group:
            scores.append((float((template*image).sum()), key, shot, slot))
    print(f'{len(cards)} shared motifs, {len(scores)} recurrences, weakest', min(scores))
    assert min(scores)[0] >= .78, sorted(scores)[:5]
    if guide is not None:
        print(f'{len(pairs)} offers vs book, weakest', min(pairs))
        assert len(pairs) == 108 and min(pairs)[0] >= .78, sorted(pairs)[:5]
    print(f'{len(held)} collection and inventory comparisons, weakest', min(held))
    assert len(held) == 18 and min(held)[0] >= .78, sorted(held)[:5]
    print('PASS 60 common cards, 108 arts, 2 reserves, 72 class choices, 12 passives, 9 oaths')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('offers', type=Path)
    parser.add_argument('--guide', type=Path)
    args = parser.parse_args()
    inspect(args.offers, args.guide)
