"""Read the two orb centres and their connector from the rendered HUD."""
from pathlib import Path
import sys
from PIL import Image


def read(folder, name, zoom):
    with Image.open(folder / f'orb-{name}.png') as source:
        image = source.convert('RGB')
        scale = min(image.width/1600, image.height/900)
        signals = []
        radius = max(2, round(1.7*zoom*scale))
        for offset in (24, 34, 44):
            x, y = round((32+zoom*offset)*scale), round((30+zoom*72)*scale)
            # Centre fill, never the thin circular border. The bridge uses
            # lilac and the inner diamonds use the lighter parchment colour.
            samples = [image.getpixel((i, j))
                       for i in range(x-radius, x+radius)
                       for j in range(y-radius, y+radius)]
            if offset == 34:
                signals.append(any(b > 145 and b-r > 16 and r-g > 18 for r,g,b in samples))
            else:
                signals.append(any(r > 192 and g > 170 and b > 145 and r > b for r,g,b in samples))
        return tuple(map(int, signals))


def check(folder):
    for name, expected in [('open', (1,0,0)), ('pair', (1,1,1)), ('fade', (0,0,0)), ('together', (1,1,1))]:
        observed = read(folder, name, 1.1 if name == 'together' else 1)
        if expected != observed:
            raise ValueError(f'orb-{name} expected {expected}, observed {observed}')
    print("PASS left orb, joined pair, expiry and simultaneous hits in enlarged HUD")


if __name__ == '__main__':
    check(Path(sys.argv[1]))
