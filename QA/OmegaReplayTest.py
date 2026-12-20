"""Run the proof reader on small, intentionally contradictory input streams."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

import OmegaReplay as replay
import HeroLayers as layers


class Rewards(unittest.TestCase):
    def setUp(self):
        # 1, 2 and 3 are valid identifiers in several unrelated pools.
        self.hands = [
            'H 60 1 2 3 -1 1 2 3 0',
            'H 90 1 2 3 -1 1 2 3 0',
            'H 95 3 1 2 1 6 1 4 1',
            'H 98 1 2 3 -1 1 2 3 2',
        ]
        self.receipts = [
            'F 60 2 0 card 1 1 1',
            'F 90 3 0 passive 1 1 1',
            'F 95 4 0 card 1 2 1',
            'F 98 5 0 calling 1 1 1',
        ]
        self.expected = ['PICKS 0 1 12 0 0 0 0 0 1 1']

    def read(self):
        return replay.offers(self.hands, self.receipts, self.expected)

    def test_valid(self):
        issued = self.read()
        self.assertEqual([row[2] for row in issued], ['card', 'passive', 'card', 'calling'])
        self.assertEqual(issued[2][3], [1, 2, 1])

    def test_same_id_in_wrong_family(self):
        for pos, text in [(1, 'F 90 3 0 card 2 1 1'), (3, 'F 98 5 0 path 1 1 1')]:
            with self.subTest(text=text):
                previous = self.receipts[pos]
                self.receipts[pos] = text
                with self.assertRaises(ValueError):
                    self.read()
                self.receipts[pos] = previous

    def test_corrupted_receipt(self):
        for text in ['F 96 4 0 card 1 2 1', 'F 95 4 0 card 1 3 1',
                     'F 95 5 0 card 1 2 1', 'F 95 4 0 card 1 2']:
            with self.subTest(text=text):
                self.receipts[2] = text
                with self.assertRaises(ValueError):
                    self.read()

    def test_redraw(self):
        for text in ['H 95 3 1 2 1 6 7 4 1', 'H 95 3 1 2 -1 6 1 4 1',
                     'H 95 3 1 2 1 4 1 4 1', 'H 95 3 1 2 1 74 1 4 1']:
            with self.subTest(text=text):
                self.hands[2] = text
                with self.assertRaises(ValueError):
                    self.read()

    def test_missing(self):
        self.receipts.pop()
        with self.assertRaises(ValueError):
            self.read()

    def test_choice(self):
        self.hands[0] = 'H 60 1 2 3 -1 1 2 3 1'
        self.receipts[2] = 'F 95 4 0 card 1 1 1'
        with self.assertRaisesRegex(ValueError, 'simulation'):
            self.read()

    def test_reserve(self):
        self.hands[0] = 'H 60 72 2 3 -1 72 2 3 0'
        self.hands[2] = 'H 95 3 72 2 1 6 72 4 1'
        self.expected = ['PICKS 0 1 12 0 0 0 0 0 72 72']
        with self.assertRaisesRegex(ValueError, 'Rank'):
            self.read()


class Overlaps(unittest.TestCase):
    clear = 'RECOVERY action=0 step=48 lead=4 steps=12 return=3 peak=0.565 cut=0'
    still = 'RECOVERY action=3 step=161 lead=3 steps=8 return=-1 peak=0 cut=0'
    gap = 'RECOVERY action=0 step=179 lead=5 steps=2 return=-1 peak=0 cut=1'

    def test_follow(self):
        log = '\n'.join([self.clear,self.still,self.gap])
        result = layers.read(log,2,180,[0]*8+[2,0,0,1])
        self.assertEqual(layers.stats(result[0]),(2,1,0,1,1,3,3))
        self.assertEqual(layers.stats(result[3]),(1,0,1,0,0,'',''))

    def test_reject(self):
        for original,bad in [('3 peak','12 peak'),('=3 peak','=-1 peak'),('=0.565','=0'),
                             ('lead=4','lead=3'),('lead=4','lead=11'),('=48','=798'),
                             ('cut=0','cut=2'),('=0.565','=1.01'),('=12','=0')]:
            with self.subTest(bad=bad),self.assertRaises(ValueError):
                layers.read(self.clear.replace(original,bad),2,800,[0]*8+[1,0,0,0])
        for lines in (self.clear,self.clear+'\n'+self.clear):
            with self.assertRaises(ValueError):
                layers.read(lines,2,800,[0]*8+[2,0,0,0])


class Victory(unittest.TestCase):
    log = ('OFFER 60 2 0 card 1 1 1\n'
           'CAPTURE arrival page=23 frame=935 tick=15\n'
           'TABLEAU hero=3 scale=1.270\n'
           'CAPTURE victory page=23 frame=1008 tick=15\n'
           'CAPTURE results page=23 frame=1110 tick=15\n'
           'COVERED weapon=1 power=0 skill=0 dodge=0\n'
           'CONTACT weapon=20 power=2 skill=1 dodge=1 overlap=2 final=0 hidden=0 starts=1\n')

    def verify(self, text):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/'Offers.tsv').write_text('F 60 2 0 card 1 1 1\n', encoding='ascii')
            return replay.check_tableau(root, text, root, '800 28 2 1 8 2 1', 20, '3')

    def test_valid(self):
        self.assertEqual(self.verify(self.log), (20, 2, 1, 1, 2, 0, 0, 1, 1, 0, 0, 0))

    def test_bad_record(self):
        for source, bad in [('hero=3', 'hero=4'), ('1.270', '1.267'), ('1008', '1007'),
                            ('victory', 'results'), ('OFFER', 'AWARD'), ('card', 'passive'),
                            ('weapon=20', 'weapon=19'), ('skill=1', 'skill=2'),
                            ('dodge=1', 'dodge=2'), ('starts=1', 'starts=0'),
                            ('COVERED','PARTIAL'), ('weapon=1 ','weapon=21 '),
                            ('overlap=2', 'overlap=16'), ('final=0', 'final=1')]:
            with self.subTest(bad=bad):
                with self.assertRaises(ValueError):
                    self.verify(self.log.replace(source, bad))


class UpperBody(unittest.TestCase):
    def test_bins(self):
        lines = [f'WEIGHT action={i} zero=0 below10=1 below25=0 below50=2 majority=6' for i in range(4)]
        rows = [[(1,4,3,2,.125,0)], [], [], []]
        events = [9]*4
        for broken in (lines[:3],lines + lines[:1],lines, [lines[0].replace('majority=6','majority=5')] + lines[1:]):
            with self.assertRaises(ValueError):
                layers.weights('\n'.join(broken), rows, events)
        lines[0]=lines[0].replace('below10=1 below25=0','below10=0 below25=1')
        self.assertEqual(layers.weights('\n'.join(lines), rows, events)[0],(0,0,1,2,6))


if __name__ == '__main__':
    unittest.main()
