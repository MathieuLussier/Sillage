"""Render private audition candidates from the approved masters, pinned VSCO clips
and Sillage synthesis. The CLI never writes into Content/Score. Use --fetch to
obtain missing CC0 clips. Keep the approved masters and recordings local.
"""
from argparse import ArgumentParser
import wave
import numpy as np
from Chamber import ROOT, Stage, RATE, SCORE, fetch
from Foley import render as texture
import CombatAudio
import Concert


# Logical mixer slots. Files from slot 25 onwards have a five-slot offset.
AMBIENCE = {
    24: 'Wind', 79: 'Rain', 80: 'Night', 69: 'Thunder',
    39: 'Docks', 40: 'Reeds', 41: 'Insects', 42: 'Abbey',
    70: 'Peat', 71: 'Hamlet', 72: 'Woods', 73: 'Shore',
    75: 'DrownedBell', 76: 'Encounter', 77: 'Success', 78: 'Failure',
    16: 'Hover', 17: 'Confirm', 18: 'Refuse', 44: 'Cards',
    49: 'Victory', 19: 'Abandon', 13: 'Travel', 286: 'Decibelle',
}


def ambience(i):
    # Masters include the approved gain and loop seams. Never trim their starts.
    name = AMBIENCE[i]
    with wave.open(str(ROOT/'Art'/'AmbienceTakes'/(name+'.wav'))) as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (RATE, 2, 2):
            raise ValueError(name)
        frames = w.readframes(w.getnframes())
    filename = 'wind' if i == 24 else f's{i if i < 20 else i-5}'
    (SCORE/(filename+'.pcm')).write_bytes(frames)


def effect(i):
    if i in AMBIENCE:
        return ambience(i)
    if i in CombatAudio.CUES:
        return CombatAudio.render(i)
    if i==81:
        return Concert.reserve_drums()
    if 20<=i<=23 or i==189:return
    filename='s'+str(i if i<20 else i-5)
    span=2.88 if i==187 else 1.84 if i==10 else 1.04
    if i>=188:span=1.58
    a=Stage(span,5917+i)
    p=a.play
    tone=.73
    space=.18
    rms=.113
    if i>=119:
        # Leave the synthesized performance intact under the acoustic transient.
        v=texture(i).astype(float)/32768
        a.mix[:len(v)]+=v
        if i<187:
            family,take=divmod(i-119,4)
            hit=('anvil','log','clave','silver','bar','anvil','silver','scrape','clave',
                 'skin','log','anvil','chimes','silver','bass','tamb','harp')[family]
            shift=(-9,-4,2,-5,-8,-6,2,-5,-4,-7,-9,-5,-5,2,-6,-6,66)[family]
            p(hit,shift+take*.62,.011+.005*take,.235 if family<13 else .38,
              .28 if family in (0,3,5,6,11,12,13) else .43,.08*(take-2))
            if family==5:
                p('tamb',-10+take,.064,.16,.25)
            if family in (9,11):p('bass',3,.001,.14,.43)
            if family==10:p('scrape',-9,.018,.32,.55)
            if family==8:p('log',4,.083,.125,.33)
            if family==14:p('bow',44,0,.29,.68)
            rms=.083 if family in (5,6,10,12,13) else .105
        elif i==187:
            p('gong',-6,.01,2.72,.52)
            p('bass',-3,1.12,1.6,.85)
            space=.51
            rms=.166
        elif i==217:
            p('horn',50,.005,.79,.92)
            p('soft',-1,.015,.69,.95)
    elif i in (10,11,86,87,117,118):
        p('soft' if i==118 else 'bass',-3,.012,1.5,.92)
        p('gong' if i%2 else 'cym',-8,0,span,.51)
        p('horn',38+(i*3)%14,.028,span*.71,.67)
    elif i==74:
        for k in range(6):
            a.noise(.021+k*.093,.074,1860+375*(k%3)+59*33,160,.47,.32)
        tone=.35
        space=.46
    else:
        # Alternate and legacy actions can still be triggered by saves or the practice room.
        h=(i-89)%9
        src=texture(119+4*h+(i%4)).astype(float)/32768
        a.mix[:len(src)]+=src*.62
        p(('anvil','log','clave','tamb','bar','skin','silver','scrape','bow')[h],
          -5+(i%4) if h!=8 else 48,.018,.41,.41)
    return a.save(filename,tone,rms,space)


def render():
    SCORE.mkdir(exist_ok=True,parents=True)
    Concert.render()
    for i in range(3):Concert.reserve_theme(i)
    for i in range(CombatAudio.END):effect(i)
    print(f'Ready: {CombatAudio.END} base assets, 9 areas, 9 matching combat layers and 1 finale')


if __name__=='__main__':
    cli=ArgumentParser()
    cli.add_argument('--fetch',action='store_true',help='Download selected CC0 sources from the pinned commit')
    bank=cli.add_mutually_exclusive_group()
    bank.add_argument('--reserve',action='store_true',help='Render shared effects, legacy themes and fallback drums')
    bank.add_argument('--music',action='store_true',help='Render the twelve Act I arrangements and nine combat parts')
    bank.add_argument('--ambience',action='store_true',help='Render ambience, menus and guide only')
    bank.add_argument('--combat',action='store_true',help='Render combat cues only, preserving the score')
    args=cli.parse_args()
    import Chamber
    from tempfile import mkdtemp
    from pathlib import Path
    if args.fetch:fetch()
    # The renderers write through both the imported alias and Chamber.Stage.
    scratch = ROOT / 'Local' / 'Auditions'
    scratch.mkdir(parents=True, exist_ok=True)
    Chamber.SCORE = SCORE = Path(mkdtemp(prefix='candidate-', dir=scratch))
    print(f'Private preview directory: {SCORE}')
    if args.reserve:
        SCORE.mkdir(exist_ok=True,parents=True)
        for i in range(3):Concert.reserve_theme(i)
        effect(81)
        for i in sorted(CombatAudio.RESERVE):effect(i)
    elif args.music:
        SCORE.mkdir(exist_ok=True,parents=True)
        Concert.render()
    elif args.ambience:
        SCORE.mkdir(exist_ok=True,parents=True)
        for i in AMBIENCE:effect(i)
    elif args.combat:
        SCORE.mkdir(exist_ok=True,parents=True)
        for i in sorted(CombatAudio.CUES):effect(i)
        print(f'Ready: {len(CombatAudio.CUES)} combat cues')
    else:
        render()
