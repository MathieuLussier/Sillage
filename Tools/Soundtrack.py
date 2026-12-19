"""Render Sillage's full score and effects. Uses local CC0 acoustic hits, pitched
orchestral samples and original synthesis. Run after Tools/Chamber.py assets
are available or pass --fetch to retrieve and verify only the needed files.
"""
from argparse import ArgumentParser
import numpy as np
from Chamber import Stage, RATE, SCORE, song, fetch
from Foley import render as texture
import CombatAudio


def cadence():
    a=Stage(6,637)
    for j,root in enumerate((38,34,36,33,38)):
        at=j*.64
        hold=3.23 if j==4 else .78
        chord=(0,7,12,16 if j==4 else 15 if not j else 16,19)
        for n,delta in enumerate(chord):
            a.play(('cello','horn','horn','strings','pipe')[n],root+delta,at+.024*n,hold,.69,-.46+n*.23)
            a.play('harp',root+delta+12,at+.066*n,1.7,.67,.27)
        a.play('bass',-3,at,1.65,.95)
    a.play('cym',-3,2.56,3.22,.54)
    a.play('chimes',-6,2.65,2.81,.32)
    a.save('laurel',.78,.201,.37)


def field(i):
    # Several independent beds, a continuous stereo bridge at every seam.
    a=Stage({24:17,79:8,80:9,81:4}[i],i,True)
    p=a.play
    if i==81:
        for k in (0,1.5,2,3.5,4,5,5.5,6.5,7):
            p('skin' if k%2 else 'soft',-3,k*.5,.75,.5,.2 if k%2 else -.08)
    elif i==79:
        for n in range(24):
            a.noise(a.rng.uniform(0,8),1.9,2100,1900,.37,(-1)**n*.81,.32,.49)
        for n in range(420):
            a.noise(a.rng.uniform(0,8),.035,a.rng.uniform(380,3550),565,a.rng.uniform(.37,.8),a.rng.uniform(-.87,.87))
    elif i==24:
        for n in range(47):
            a.noise(a.rng.uniform(0,17),a.rng.uniform(2,6),a.rng.uniform(140,675),205,.28,(-1)**n*.86,.42,.53)
    else:
        for n in range(24):
            a.noise(a.rng.uniform(0,9),1.87,993,625,.17,(-1)**n*.75,.41,.55)
        for n in range(42):
            a.noise(a.rng.uniform(0,9),.11,a.rng.uniform(2700,4800),94,.12,a.rng.uniform(-.77,.77))
    a.save('wind' if i==24 else 's'+str(i-5),.22 if i==24 else .43,.041 if i==24 else .085,0)


def effect(i):
    if i in CombatAudio.CUES:
        return CombatAudio.render(i)
    if i in (24,79,80,81):
        field(i)
        return
    if 20<=i<=23 or i==189:return
    filename='s'+str(i if i<20 else i-5)
    span=2.88 if i in (19,29,48,49,69,187) else 1.84 if i in (9,10,12,13,44,75,77,78) else 1.04
    if i in (16,17,18):span=(.19,.49,.33)[i-16]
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
        elif i in (188,212):
            for j,n in enumerate((55,62,67,71) if i==188 else (50,53,57,64)):
                p('harp',n,.128*j,1.04,.85,(-1)**j*.28)
            p('strings',62 if i==188 else 57,.1,1.3,.54)
        elif 213<=i<=217:
            p('horn',(53,43,38,41,50)[i-213],.005,.79,.92)
            p('soft',-1,.015,.69,.95)
        else:
            p(('clave','tamb','log','bar','tamb','skin','clave')[i-218],
              (-6,-9,-6,-11,-7,-5,-9)[i-218],.012,.218,.34)
            tone=.61
            rms=.071
    elif i in (9,13,16,17,18,19,44,49,75,77,78):
        # UI and feedback share an interval family, never the combat attack.
        notes={9:(62,69,74),13:(74,81),16:(74,),17:(62,69),18:(49,45),19:(50,46,45,38),
               44:(62,65,69),49:(50,57,62,69),75:(50,62),77:(57,62,69),78:(53,50,45)}[i]
        for j,k in enumerate(notes):
            at=j*(.062 if i in (17,18) else .271 if i==19 else .154)
            p('harp' if i not in (18,19,78) else 'bow',k,at,1.2,.85,.16*(-1)**j)
        if i in (16,17,18):
            p('clave' if i!=18 else 'log',-7,0,.108,.32)
            tone=.5
        else:
            p('bell' if i in (49,75) else 'silver',-6,.024,1.54,.28)
            p('strings' if i!=19 else 'cello',notes[-1]-12,.06,span*.84,.43)
            space=.37
    elif i in (10,11,12,29,48,69,86,87,117,118):
        p('soft' if i==118 else 'bass',-3,.012,1.5,.92)
        p('gong' if i%2 else 'cym',-8,0,span,.51)
        p('horn',38+(i*3)%14,.028,span*.71,.67)
        if i==69:
            for j in range(4):a.noise(j*.33,1.4,85,56,.94,.21*(-1)**j,.02,.9)
        if i==48:
            p('bass',-8,.6,2.1,.91)
            p('cello',38,.24,2.4,.69)
    elif i in (39,40,41,42,70,71,72,73,74,76):
        if i in (39,40,73):
            # Ripples among the reeds.
            for k in range(15):
                a.noise(k*.04,.15,642+133*k,400,.27,float(a.rng.uniform(-.52,.52)))
        elif i in (41,72,74):
            for k in range(6):
                a.noise(.021+k*.093,.074,1860+375*(k%3)+59*(i-41),160,.47,.32)
        else:
            p('scrape',-6,.025,.7,.34)
            p('pipe' if i!=42 else 'cello',69+i%11 if i!=42 else 36,.012,.61,.49)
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
    for i in range(14):song(i)
    cadence()
    for i in range(CombatAudio.END):effect(i)
    print(f'Ready: {CombatAudio.END} base assets, 9 areas, 9 matching combat layers and 1 finale')


if __name__=='__main__':
    cli=ArgumentParser()
    cli.add_argument('--fetch',action='store_true',help='Download selected CC0 sources from the pinned commit')
    cli.add_argument('--combat',action='store_true',help='Render combat cues only, preserving the score')
    args=cli.parse_args()
    if args.fetch:fetch()
    if args.combat:
        SCORE.mkdir(exist_ok=True,parents=True)
        for i in sorted(CombatAudio.CUES):effect(i)
        print(f'Ready: {len(CombatAudio.CUES)} combat cues')
    else:
        render()
