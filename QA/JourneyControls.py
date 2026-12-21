"""Trace real menu inputs, payment, power cooldown and selected copies.

For a single, uninterrupted run followed by a cold inspection. A completed
report does not assert that a person found the menus clear, that a physical
controller was used or that uncapped performance is acceptable.
"""
import argparse
import json
import math
from JourneyProof import CASES, engine_rows, fields, insist
from JourneyScenes import audit
from JourneySteps import archive, equipment, snapshots


def tagged(rows, name):
    return [fields(s) for s in rows if s.startswith(name+' ')]


def per_act(rows, name):
    events = tagged(rows, name)
    numbered = {int(s['act']): s for s in events}
    insist(len(events) == len(numbered) and list(numbered) == sorted(numbered), 'duplicate or out of order '+name)
    return numbered


def stamp(s):
    t, i = map(int, s.split(':'))
    insist(t >= 0 and 0 <= i < 60, 'time')
    return t, i


def roll(packed):
    return (packed & 0x7fff) >> 6


def power_terms(a):
    return dict(amulet=roll(a.gear[7]), sigil=int(bool(a.sigils & 4)), charm=int(a.charm == 3),
                 set=int(sum((p & 15) in (3, 4, 7) for p in a.gear[2:]) >= 2), cloak=int(a.gear[1] & 15 == 8),
                 meta=int(bool(a.passives[12])), mastery=sum(a.perks[25:35])+a.perks[56],
                 rank=(0, 22, 31, 43)[a.perks[27]])


def power_seconds(a):
    terms = power_terms(a)
    talent = a.talents
    predicted = 5.*(.78 if terms['sigil'] else 1.)*(.88 if terms['charm'] else 1.)
    predicted *= (1-terms['amulet']*.01)*(.92 if terms['set'] else 1.)*(.91 if terms['cloak'] else 1.)
    predicted *= (.92 if talent & 4 else 1.)*(.90 if terms['meta'] else 1.)*(1-.01*terms['rank'])
    predicted /= 1+.075*terms['mastery']
    return predicted


def memory_casts(rows, books):
    return casts_for(rows, books, (1, 2, 3, 4))


def casts_for(rows, books, acts):
    activations = per_act(rows, 'BATTLE')
    insist(tuple(activations) == acts, 'one real activation in every act')
    worn = tagged(rows, 'WEARING')
    insist(len(worn) == 6*len(acts), 'six references at each cast')
    results = []
    for act, cast in activations.items():
        clock = stamp(cast['t'])
        previous = [b for b in books if b.act == act and b.clock <= clock and b.cleared < act]
        later = [b for b in books if b.act == act and b.clock > clock]
        insist(previous and later, 'missing snapshots around activation')
        a, b = previous[-1], later[0]
        n = int(cast['cast'])
        insist(a.hero == 3 and a.kit == b.kit and a.casts <= n <= b.casts and n > previous[0].casts
               and int(cast['ticks']) == 26 and int(cast['enemies']) > 0,
               'cast counter, timing or hero')
        equipment(a, a.kit)
        lines = [c for c in worn if int(c['act']) == act]
        insist([int(c['slot']) for c in lines] == list(range(6)), 'incomplete references')
        for i, c in enumerate(lines):
            insist(int(c['copy']) == a.worn[i] and int(c['item']) == a.gear[2+i] and
                   tuple(map(int, c['traits'].split(','))) == a.imprint[6*i:6*i+6], 'wrong item or inscription')
        talent = a.talents
        extra = (0, 35, 60, 100)[a.perks[47]]
        hp = 84 + 10*a.passives[0] + 12*bool(talent & 2) + extra
        insist(int(cast['tree']) == talent and float(cast['max']) == hp == a.alive[1],
               'wrong tree or maximum life')
        chance = .05 if talent & 1 else 0.
        insist(abs(float(cast['crit'])-chance) < 1e-6 and
               abs(float(cast['helmet'])-roll(a.gear[3])*.005) < 1e-6, 'old critical modifier still applied')
        terms = power_terms(a)
        insist(all(int(cast[k]) == v for k, v in terms.items()), 'modifier mismatch')
        predicted = power_seconds(a)
        actual = float(cast['cd'])
        insist(abs(actual-predicted) < 2e-6, 'measured cast delay differs from the recorded equipment and ranks')
        results.append(dict(act=act, at=clock, cast=n, seconds=actual, expected=predicted, hp=hp, crit=chance,
                            terms=terms, worn=a.worn, tree=talent, before=a.serial, after=b.serial, source=a.digest))
    return results


def previews(rows, books):
    # H3 permanent and temporary modifiers are independently re-read from
    # the selected kit on disk, before and after each passage.
    result = []
    for act, data in per_act(rows, 'PREVIEW').items():
        before = next(s for s in books if s.cleared == act)
        after = next(s for s in books if s.act == act+1)
        insist(before.hero == after.hero == 3 and before.progress[:4] == after.progress[:4], 'preview interval')
        values = {}
        for snapshot, label, mastery in [(before,'old','focus'),(after,'new','nextFocus')]:
            ranks = sum(snapshot.perks[25:35]) + snapshot.perks[56]
            insist(int(data[mastery]) == ranks, 'mastery ranks at the halt')
            power = power_seconds(snapshot)
            shift = 7./(1+.055*ranks)
            insist(abs(float(data[label+'Power'])-power)<2e-6 and
                   abs(float(data[label+'Shift'])-shift)<2e-6, 'misleading preview of either cooldown')
            values[label]=dict(serial=snapshot.serial, focus=ranks, power=power, shift=shift)
        result.append(dict(act=act, **values))
    insist(len(result)==3,'missing halt')
    return result


def performance(rows, require_both, acts=(1,2,3,4)):
    insist(acts in ((1,), (1,2,3,4)), "supported performance span")
    times = []
    for sample in tagged(rows, 'FRAME_MS'):
        n = int(sample['samples'])
        a = int(sample['act'])
        b = sample['band']
        insist((a, b) not in [(p['act'],p['band']) for p in times] and
               a in acts and b in ('quiet','crowd') and n > 0, 'clock band')
        values = {k: float(sample[k]) for k in ('p50','p95','peak')}
        insist(0 < values['p50'] <= values['p95'] <= values['peak'] and
               math.isfinite(values['peak']), 'invalid time distribution')
        times.append(dict(act=a,band=b,samples=n,quality=int(sample['quality']),**values))
    insist(len({s['quality'] for s in times}) == 1, 'missing clock or changed quality')
    bands = {s['band'] for s in times}
    complete = bands == {'quiet','crowd'}
    insist(complete or not require_both, 'no performance comparison without both clock bands')
    excluded = per_act(rows, 'CAPTURE_MS')
    insist(tuple(excluded) == acts, 'not all capture overhead recorded')
    return dict(bands=times, excluded=excluded, bothBands=complete,
                missing=sorted({'quiet','crowd'}-bands))


def separate(rows,paid):
    complete,=tagged(rows,'TRAVEL')
    if 'clocks' not in complete:
        # Historical captures did not exclude the journal during a halt.
        # Do not promote them to an independent menu time.
        return None
    insist(complete['clocks']=='2','unknown timing method')
    intervals=per_act(rows,'TIMES')
    stops=per_act(rows,'STOP')
    rests=per_act(rows,'REST')
    insist(list(intervals)==[1,2,3,4] and list(stops)==list(rests)==[1,2,3],
           'four measured acts and three halts required')
    def seconds(value):
        insist(value.endswith('s'),'wall time unit')
        n=float(value[:-1])
        insist(math.isfinite(n) and n>=0,'wall time')
        return n
    start=0
    segments=[]
    for act,d in intervals.items():
        move,fight,end=[int(d[k]) for k in ('moveSteps','combatSteps','step')]
        insist(min(move,fight)>0 and start+move+fight==end and d['samples']=='confirmed' and
               d['nearby']=='14m','simulation steps')
        for count,key in [(move,'travel'),(fight,'combat')]:
            insist(abs(count/60-float(d[key]))<=.000501,'seconds vs steps')
        choice=float(d['choiceReal'])
        insist(math.isfinite(choice) and choice>=0,'invalid menu time')
        pause=0.
        if act in stops:
            s,t=stamp(stops[act]['t'])
            pause=seconds(rests[act]['elapsed'])
            insist(s*60+t==end and pause>0,'stopped at a different instant')
        segments.append(dict(act=act,endStep=end,moveSteps=move,combatSteps=fight,
                             menuSeconds=choice,haltSeconds=pause))
        start=end
    real={k:seconds(complete[k]) for k in ('menus','rests','haltJournal','resultJournal','total')}
    # Per-act readings and sums are rounded independently to a millisecond.
    insist(abs(sum(s['menuSeconds'] for s in segments)-real['menus'])<=.002501 and
           abs(sum(s['haltSeconds'] for s in segments)-real['rests'])<=.002001 and
           (0<real['haltJournal']<real['rests'] if paid else real['haltJournal']==0) and
           real['resultJournal']>0 and real['total']>real['menus']+real['rests']+real['resultJournal'],
           'unreconciled menu, journal or halt clocks')
    return dict(segments=segments,realSeconds=real,simulationSteps=start,
                moveSeconds=sum(s['moveSteps'] for s in segments)/60,
                combatSeconds=sum(s['combatSteps'] for s in segments)/60)


def spread(rows, players):
    best = per_act(rows, 'SPACING')
    insist(list(best) == [1,2,3,4], 'not enough common poses')
    for s in best.values():
        stamp(s['t'])
        insist(0 <= int(s['first']) < int(s['second']) < players, 'seats')
        measured = math.hypot(float(s['ax'])-float(s['bx']),float(s['ay'])-float(s['by']))
        insist(abs(float(s['metres'])-measured) < .0001, 'distance in host view')
    return best

def halt_actions(rows, player_count, paid, source, *, first_only=False):
    # An A01 halt spans a single act. It cannot stand in for the four
    # passages (including the results journal) of a complete journey.
    travel_acts=[1] if first_only else [1,2,3,4]
    halt_acts=[1] if first_only else [1,2,3]
    profile, = tagged(rows, 'JOURNAL')
    insist(profile['controls'] in ('1','2','3','4') and profile['language'] in ('fr','en') and profile['size'] in ('0','1','2'),
           'reading profile')
    captures = {}
    for i, row in enumerate(rows):
        if not row.startswith('CAPTURE '):
            continue
        key = row.split()[1]
        insist(key not in captures and key in source,'wrong image')
        captures[key] = dict(fields(row), index=i)
    def sequence(act, names):
        chain = [captures['A%d-%s'%(act,name)] for name, _ in names]
        insist(all(int(at['page']) == wanted for at,(_,wanted) in zip(chain,names)), 'wrong menu')
        insist(all(int(x['frame']) < int(y['frame']) and x['index'] < y['index']
                   for x,y in zip(chain,chain[1:])), 'control order')
        return chain
    if player_count == 1:
        powers = per_act(rows,'READ')
        insist(list(powers) == travel_acts and all(int(r['choices'])>0 for r in powers.values()), 'travel journal')
        for act in travel_acts:
            sequence(act,[('powers',8),('entry',8)])
    edits = [('compare',22),('build',22),('history',22),('quote',22),('forge',22),('branch',16),('tree',16)]
    milestones = ['Pointer selected the exact copy','Journal open during comparison','Visible history from I',
                  'Selection and focus restored','Newly received copy selected','Journal preserves selected Forge operation',
                  'Quoted price matches','Cancelled quote without payment','Confirmed exactly one Forge',
                  'Receipt shows actual Forge','Existing talent selected','Branch points actually returned',
                  'Spent a real point','Journal while editing tree','Journal returned to the new branch']
    if profile['controls'] in ('2','3','4'):
        edits.append(('technique',16))
        milestones.insert(-1,'Current and planned technique')
        previews = per_act(rows,'PREVIEW')
        insist(list(previews) == (halt_acts if paid else []), 'duplicate or missing technique preview')
    halts = per_act(rows, 'STOP')
    insist(list(halts)==halt_acts, 'missing halt')
    for act in halt_acts:
        chain = sequence(act, [('stop',27)]+(edits if paid else [])+[('prepared',27)])
        insist(all(int(v['tick']) == stamp(halts[act]['t'])[1] and int(v['enemies']) == 0 for v in chain),
               'not at rest')
        window = rows[chain[0]['index']:chain[-1]['index']+1]
        steps = [n for line in window for n, label in enumerate(milestones)
                 if line.startswith('PASS '+label)]
        insist(steps == (list(range(len(milestones))) if paid else []),'missing, duplicate or unsolicited input')
    if first_only:
        return profile,captures
    if profile['controls']=='4':
        sequence(4,[('farewell',23),('fall',23),('salute',23),('results',23),('journal',23)])
    elif profile['controls']=='3':
        sequence(4,[('farewell',23),('fall',23),('results',23),('journal',23)])
    else:
        sequence(4,[('results',23),('journal',23)])
    for label in ['Cumulative journal from the last screen','Results still open']:
        insist(sum(s.startswith('PASS '+label) for s in rows) == 1, 'no journal at the end')
    return profile,captures


def read_controls(rows, player_count, paid, source, require_both=True):
    # This reader accepts one full journey only. The cold visit has
    # its own menu and clock. Do not join partial sessions by tag.
    starts = [n for n,s in enumerate(rows) if s.startswith('JOURNEY ')]
    insist(len(starts) == 2 and starts[0] == 0 and fields(rows[starts[1]])['openVault'] == '1', 'one run and cold inspection')
    rows = rows[:starts[1]]
    profile,captures=halt_actions(rows,player_count,paid,source)
    result=dict(controls=profile, changes=3 if paid else 0, pictures=len(captures), timings=performance(rows,require_both))
    times=separate(rows,paid)
    if times is not None:
        result['duration']=times
    return result


def check(case, players, normal, controls_only=False):
    observed = audit(case,players,normal,True)
    result = []
    for peer in observed['samples']:
        index = peer['peer']
        root = CASES/case
        base = root/'Saved/BancEssai'
        if players>1: base = base/('Peer%d'%index)
        rows,_ = engine_rows(root,index,(base/'run.log').read_text('utf-8-sig').splitlines())
        paid = peer['paid']>0
        data = read_controls(rows,players,paid,peer['images'],not controls_only)
        data.update(peer=index,seat=peer['seat'],module=peer['module'],stage=peer['stage'])
        if players>1 and index==1:data['spacing']=spread(rows,players)
        if players==1 and paid:
            steps=archive(case,peer['stage'],False)
            data['writes']=steps['stored']
            samples = snapshots(root)
            data['casts']=memory_casts(rows,samples)
            if data['controls']['controls'] in ('2','3','4'):
                data['cooldownPreviews'] = previews(rows, samples)
            data['procs']=per_act(rows,'RUNE')
        result.append(data)
    return dict(case=case,players=players,normal=normal,controlsOnly=controls_only,profiles=result)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('case')
    cli.add_argument('--players',type=int,choices=range(1,5),default=1)
    cli.add_argument('--normal-speed',action='store_true')
    cli.add_argument('--controls-only',action='store_true',help='check the user actions without certifying a calm and busy frame comparison')
    args=cli.parse_args()
    print(json.dumps(check(args.case,args.players,args.normal_speed,args.controls_only),indent=2))
