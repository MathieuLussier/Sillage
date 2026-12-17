"""Summarize completed simulations. No external packages required."""
from pathlib import Path
from statistics import mean, median
import sys

folder = Path(__file__).resolve().parents[1] / 'Local' / 'SimCpp'
lines = Path(sys.argv[1] if len(sys.argv) > 1 else folder / 'normal.txt').read_text(encoding='utf-8-sig').splitlines()
header = next(i for i, row in enumerate(lines) if row.startswith('hero seed '))
fields = lines[header].split()
data = [dict(zip(fields, row.split(), strict=True)) for row in lines[header+1:] if row.strip()]
columns = ('kills', 'dealt', 'taken', 'choices', 'firstBossSec')
print('hero survivors total median_seconds mean_kills mean_dealt mean_taken mean_choices first_boss_seconds')
for hero in range(5):
    runs = [r for r in data if int(r['hero']) == hero]
    cleared = [r for r in runs if int(r['sec']) == 900]
    print(hero, len(cleared), len(runs), median(int(r['sec']) for r in runs),
          *(round(mean(float(r[k]) for r in cleared), 1) if cleared else None for k in columns))
lost = sorted(int(r['sec']) for r in data if int(r['sec']) < 900)
print('deaths', len(lost), lost)
print('first reward', min(int(r['firstSec']) for r in data), max(int(r['firstSec']) for r in data))
print('total seconds', sum(int(r['sec']) for r in data))
print('assisted runs excluded')
