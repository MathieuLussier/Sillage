"""Audit the bank offline. --rebuild renders only inside a fresh local directory.
Requires the approved masters and the pinned VSCO clips in Local/A11/VSCO.
"""
import argparse
import hashlib
import sys
import wave
from pathlib import Path
import numpy as np

ROOT=Path(__file__).resolve().parents[1]
BANK=ROOT/'Content/Score'
RATE=32000


def check_heroes(files):
    # Independent of the renderer: wrong pilot order, an old take left in the
    # rotation, or a review-player gap must fail even when all files are valid.
    expected = [('Sword', 1), ('Axe', 1), ('Bow', 4), ('Staff', 4), ('Hammer', 2),
                ('Twins', 1), ('Ice', 1), ('Scythe', 1), ('Bone', 4)]
    for hero, (name, count) in enumerate(expected):
        with wave.open(str(ROOT/'Art'/'WeaponTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels()) == (RATE, 2, 2)
            assert w.getnframes() == 40000*count, name
            master = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(count, -1, 2)
        for take in range(4):
            check_take(files[f's{114+4*hero+take}'], master[take % count])
        for suffix, first in [('Power', 189), ('Skill', 198)]:
            with wave.open(str(ROOT/'Art'/'AbilityTakes'/(name+suffix+'.wav'))) as w:
                assert (w.getframerate(), w.getsampwidth(), w.getnchannels()) == (RATE, 2, 2)
                assert w.getnframes() == 49280, (name, suffix)
                ref = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2)
            check_take(files[f's{first+hero}'], ref)
    print('PASS 36 attacks and 18 abilities match the approved masters, including onsets and tails')


def check_bestiary(files):
    # File numbers on disk, not logical event IDs. The Regent shares neither
    # its call nor its phase transition with the old bestiary bosses.
    checks = [('RegentPhase', 182, 92160)]
    for i in range(15):
        checks.extend([(f'Foe{i}Warn', 220+i, 23680), (f'Foe{i}Fall', 235+i, 23680)])
    for i in range(8):
        checks.extend([(f'Breed{i+1}Warn', 48+i, 23680), (f'Breed{i+1}Fall', 56+i, 23680)])
    for i, name in enumerate(('Foe15', 'Foe16', 'Foe17', 'Foe18', 'Regent',
                              'Foe16Thorn', 'Foe16Glass', 'Foe17Root', 'Foe17Frost',
                              'Foe18Burrow', 'Foe18Mirror', 'Foe19', 'Foe21', 'Foe22', 'Foe23', 'Foe24')):
        call = (185, 186, 187, 188, 212)[i] if i < 5 else 250+i-5
        checks.extend([(name+'Warn', call, 49280), (name+'Fall', 261+i, 49280)])
    assert len({number for _, number, _ in checks}) == 79
    for name, number, frames in checks:
        with wave.open(str(ROOT/'Art'/'BestiaryTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()) == (RATE, 2, 2, frames), name
            ref = np.frombuffer(w.readframes(frames), '<i2').reshape(-1, 2)
        check_take(files[f's{number}'], ref)
    print('PASS 79 bestiary cues match approved masters, including variants and phase II')


def check_contacts(files):
    for name, first, count in [('Impact', 277, 1), ('Critical', 158, 4),
                               ('Block', 278, 1), ('Break', 279, 1),
                               ('Hurt', 170, 4), ('Heal', 178, 4),
                               ('Dash', 280, 1), ('Shards', 166, 4)]:
        with wave.open(str(ROOT/'Art'/'ContactTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()) == (RATE, 2, 2, 49280), name
            ref = np.frombuffer(w.readframes(49280), '<i2').reshape(-1, 2)
        for take in range(count):
            check_take(files[f's{first+take}'], ref)
    print('PASS 8 combat effects and all 20 takes match the approved masters')


def check_ambience(files):
    names = ('Wind Rain Night Thunder Docks Reeds Insects Abbey Peat Hamlet Woods Shore '
             'DrownedBell Encounter Success Failure Hover Confirm Refuse Cards Victory Abandon Travel Decibelle').split()
    numbers = (74, 75, 64, 34, 35, 36, 37, 65, 66, 67, 68, 70, 71, 72, 73, 16, 17, 18, 39, 44, 19, 13, 281)
    lengths = [17*RATE, 8*RATE, 9*RATE, 92160] + [33280]*8 + [49280]*4
    lengths.extend((6080, 15680, 10560, 49280, 92160, 92160, 58880, 8500))
    for key, name, frames in zip(['wind'] + [f's{i}' for i in numbers], names, lengths, strict=True):
        with wave.open(str(ROOT/'Art'/'AmbienceTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()) == (RATE, 2, 2, frames), name
            assert files[key].read_bytes() == w.readframes(frames), name
    print('PASS 24 ambience, encounter, menu and guide masters match including full loop durations')


def check_actions(files):
    # On-disk slots, including redirected accents. A single step must never
    # contain the three-contact demonstration from the review player.
    names = ('Path Grass Stone Water Bones Creature Summon Stomp Frost Steam Prison '
             'Soul Alarm Reinforcements Entrance Revive').split()
    numbers = (214, 215, 216, 217, 213, 218, 219, 211, 38, 45, 46, 47, 208, 209, 43, 183)
    for name, number in zip(names, numbers, strict=True):
        frames = 92160 if number == 43 else 49280 if number in (38, 45, 46, 47) else 50560
        with wave.open(str(ROOT/'Art'/'ActionTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()) == (RATE, 2, 2, frames), name
            ref = np.frombuffer(w.readframes(frames), '<i2').reshape(-1, 2)
        check_take(files[f's{number}'], ref)
    print('PASS 8 single contacts and 8 combat signals match the approved masters')


def check_echoes(files):
    checks = [('Windup', 174, 33280, 4), ('PetStrike', 150, 15680, 4),
              ('PetEnd', 285, 15680, 1), ('Pulse', 210, 49280, 1),
              ('Spark', 282, 33280, 1), ('Chain', 283, 33280, 1),
              ('Glade', 207, 50560, 1), ('Discovery', 284, 58880, 1)]
    for name, first, frames, count in checks:
        with wave.open(str(ROOT/'Art'/'EchoTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels(), w.getnframes()) == (RATE, 2, 2, frames), name
            ref = np.frombuffer(w.readframes(frames), '<i2').reshape(-1, 2)
        for take in range(count):
            check_take(files[f's{first+take}'], ref)
    print('PASS 8 echoes across 14 samples including weapon preparation and summons')


def check_take(path, master):
    sound = np.fromfile(path, '<i2').reshape(-1, 2).astype(float)
    assert np.max(abs(sound[:RATE//30])) > .04*np.max(abs(sound)), path
    # Align by cross-correlation, without assuming the trim point.
    ref = master.astype(float)
    x = np.fft.rfft(ref.mean(axis=1))
    y = np.fft.rfft(sound.mean(axis=1), len(ref))
    start = np.argmax(np.fft.irfft(x * y.conj()))
    clip = ref[start:start+len(sound)]
    assert clip.shape == sound.shape and np.corrcoef(clip.ravel(), sound.ravel())[0, 1] > .99, path
    assert np.sum(clip**2) > .99*np.sum(ref**2), path


def check_reserve(files):
    # The four variants are consecutive in each WAV, with no player spacing.
    for name, first, count in [('MagicPulse', 162, 4), ('GenericFall', 154, 4),
                               ('Run', 20, 1), ('Level', 9, 1), ('Storm', 12, 1), ('Wave', 24, 1)]:
        with wave.open(str(ROOT/'Art'/'ReserveTakes'/(name+'.wav'))) as w:
            assert (w.getframerate(), w.getsampwidth(), w.getnchannels()) == (RATE, 2, 2), name
            frames, rest = divmod(w.getnframes(), count)
            assert not rest, name
            for take in range(count):
                assert files[f's{first+take}'].read_bytes() == w.readframes(frames), (name, take)
    for key, bpm in [('m1', 94), ('m2', 116), ('m3', 136)]:
        assert files[key].stat().st_size == round(RATE * 16 * 4 * 60 / bpm) * 4, key
    assert files['s76'].stat().st_size == RATE * 4 * 4
    print('PASS 12 shared and legacy effects match the masters, 4 fallback loops retain their timing')


def audit():
    files={f.stem:f for f in BANK.glob('*.pcm')}
    tracks={f'act{k}' for k in range(9)}|{f'surge{k}' for k in range(9)}
    base={'wind','laurel'}|{f'm{k}' for k in range(4)}|{f's{k}' for k in range(286)}
    assert set(files)==base|tracks, set(files)^(base|tracks)
    loops=tracks|{'wind','s74','s75','s76','s184'}|{f'm{k}' for k in range(4)}
    seen=set()
    for name,file in files.items():
        data=file.read_bytes()
        digest=hashlib.sha256(data).digest()
        assert digest not in seen,name
        seen.add(digest)
        x=np.frombuffer(data,dtype='<i2').reshape(-1,2).astype(float)/32768
        assert len(x)>.12*RATE and not np.array_equal(x[:,0],x[:,1]),name
        assert np.min(x.std(axis=0))>.004 and np.max(abs(x))<.96,name
        assert np.max(abs(x.mean(axis=0)))<.012,name
        if name in loops:
            assert np.max(abs(x[0]-x[-1]))<.001,name
        else:
            assert np.max(abs(x[[0,-1]]))<.001,name
    assert files['laurel'].stat().st_size==6*RATE*4
    for k in range(9):
        frames=files[f'act{k}'].stat().st_size//4
        stem=files[f'surge{k}'].stat().st_size//4
        assert abs(frames-3*stem)<=1,(k,frames,stem)
    print(f'PASS {len(seen)} unique stereo assets, level, DC, endings, {len(loops)} seamless loops')
    print('PASS 9 location/stem pairs, 24 bars vs 8 bars within 1 frame at 32000 Hz')
    check_heroes(files)
    check_bestiary(files)
    check_contacts(files)
    check_ambience(files)
    check_actions(files)
    check_echoes(files)
    check_reserve(files)
    return files


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--rebuild',action='store_true')
    args=parser.parse_args()
    if not __debug__:
        raise RuntimeError("Enable assertions")
    files=audit()
    if args.rebuild:
        sys.path.insert(0,str(ROOT/'Tools'))
        import Chamber
        import Soundtrack
        from tempfile import TemporaryDirectory
        (ROOT/'Local').mkdir(exist_ok=True)
        scratch = TemporaryDirectory(dir=ROOT/'Local', prefix='verify-score-')
        temp = Path(scratch.name)
        Chamber.SCORE=Soundtrack.SCORE=temp
        Soundtrack.render()
        assert {p.name for p in temp.glob('*.pcm')} == {p.name for p in files.values()}
        for file in files.values():
            assert file.read_bytes()==(temp/file.name).read_bytes(),file.name
        scratch.cleanup()
        print(f'PASS {len(files)} regenerated PCM files identical to the bank')
