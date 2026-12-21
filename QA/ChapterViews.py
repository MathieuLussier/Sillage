"""Check material submissions and the paired impact rehearsal. No victory credit."""
import argparse
import hashlib
import json
import re
from pathlib import Path
from ChapterSeeds import draw
from JourneyProof import ROOT, fields, insist, module_bytes, resources, preview_option
from JourneyScenes import png

SCENES=ROOT/'Local/Phase6/Scenes'
INITIAL='first second fourth seventh coast'.split()
KEYS='trace omen gate approach arrival prepare closing dodge impact clear change after opening'.split()


def selection(stage,group):
    insist(1<=stage<=12,'invalid catalogue')
    pairs={}
    # One seed per pair. In a district use the same layout for different
    # guardians so outdoor markers can be compared at consistent camera range.
    for act in range(1,min(stage,4)+1):
        n=1+(stage-act)//4
        targets={(act,i,j) for i in range(1,4 if act==1 else n+1) for j in range(1,n+1)}
        for seed in range(1,4097):
            i,j,plan=draw(seed,act,stage)
            key=(act,i,j)
            if key in targets and plan==74:
                pairs[key]=seed
                targets.remove(key)
            if not targets:break
        insist(not targets,'missing comparison seed')
    if group=='One':return [(1,917)]
    if group=='Classic':return [(1,pairs[1,1,1])]
    def keep(a,i,j):
        return (group=='All' or group=='Sample' and i==j or group=='Others' and i!=j or
                group=='New' and (a==1 and stage==1 or (max(i,j)-1)*4+a==stage or
                                  a==1 and (j-1)*4+1==stage))
    return [(a,pairs[a,i,j]) for a,i,j in sorted(pairs) if keep(a,i,j)]


def specification(stage,group):
    return '+'.join('%d.%d'%key for key in selection(stage,group))


def black_ratio(file):
    # Pixel sampling only, no image edits. Exclude HUD corners.
    from PIL import Image
    with Image.open(file) as image:
        insist(image.mode in ('RGB','RGBA'),'unexpected colour format')
        w,h=image.size
        rgb=image.load()
        points=[max(rgb[x,y][:3]) for x in range(w//6,w*5//6,8) for y in range(h//6,h*5//6,8)]
        return round(sum(v<=2 for v in points)/len(points),6)


def subjects(exercise):
    if exercise==1:return range(1,6)
    if exercise==2:return range(6,14)
    insist(exercise==0,'unknown exercise')
    return [0]


def cues(item,first,kind=-1):
    if item==1:return 'prepare flanks centre closing dodge impact clear'.split()
    if 2<=item<=5:return 'prepare closing release dodge impact clear'.split()
    if item and int(kind)==4:return 'prepare closing dodge release impact clear'.split()
    if item:return 'prepare closing dodge impact clear'.split()
    return (INITIAL if first else [])+KEYS


def exercise_witness(record,data):
    import math
    takes=record['takes'];item=record['subject'];receipt=record['exercise']
    expected=(0,20,1,12,2,9,4,4,16,16,16,16,11,18)
    insist(int(receipt['source'])==expected[item] and int(receipt['id'])==item,'wrong caster')
    due=int(data['due']);declared=int(receipt['zones'])
    insist(int(receipt['predicted'])==due and takes['prepare']['age']==1 and
           int(receipt['expired'])+28==takes['clear']['age'] and int(data['end'])==takes['clear']['age']+6 and
           int(receipt['signals'])==declared and int(data['phase'])==int(data['next'])==0,'invalid lifetime')
    hit=takes['dodge']['state'];first=takes['prepare']['state']
    insist(int(first['zones'])==declared and int(takes['clear']['state']['zones'])==0 and
           int(takes['clear']['state']['shots'])==0,'uncleared field or projectile')
    insist(len({v['state']['hp'] for v in takes.values()})==1 and float(first['hp'])>0,'damage during evasion')
    insist(all(v['frame']-v['age']==takes['prepare']['frame']-1 for v in takes.values()),'skipped frame')
    px,py=(float(hit[k]) for k in ('px','py'))
    ax,ay,bx,by=(float(receipt[k]) for k in ('ax','ay','bx','by'))
    dx,dy=bx-ax,by-ay
    t=max(0,min(1,((px-ax)*dx+(py-ay)*dy)/(dx*dx+dy*dy or 1)))
    depth=float(hit['width'])-math.hypot(px-ax-dx*t,py-ay-dy*t)
    insist(depth>0 and abs(depth-float(hit['inside']))<.003,'guide disagrees with the actual hit boundary')
    if int(hit['shape'])==4:
        insist(takes['release']['age']==due and int(takes['impact']['state']['zones'])>0 and
               int(receipt['expired'])>due+5,'persistent zone timing')
    if item==1:
        insist([int(takes[k]['state']['zones']) for k in ('flanks','centre','dodge','impact')]==[3,1,1,0] and
               takes['flanks']['age']+1==int(receipt['flanks'])==75 and due==123 and declared==3 and
               abs(float(hit['width'])-1.4)<.001,'incorrect split or delayed centre')
    if 2<=item<=5:
        insist(int(receipt['launch'])==takes['release']['age']==takes['closing']['age']+13 and
               int(hit['shape'])==(100 if item<4 else 101) and declared==0,'no release')
        if item>=4:insist(int(takes['release']['state']['shots'])==(1 if item==4 else 3) and
                          int(hit['shots']) and abs(float(hit['width'])-.55)<.001,'wrong flight')
    else:
        insist(int(receipt['launch'])==0 and takes['closing']['age']==due-13 and
               int(hit['zones'])>0 and declared>0,'no armed zone')


def director(rows,manifest):
    stage=manifest['stage'];view=manifest['view']
    presets=selection(stage,manifest['selection'])
    insist(specification(stage,manifest['selection'])==manifest['pairs'],'changed set of study draws')
    lean=int(view in (1,3));enhanced=int(view in (2,3));crowd=4 if lean else 1
    expected=dict(staged=1,pairs=len(presets),view=view,stage=stage,quality=0 if lean else 2,
                  enhanced=enhanced,palette=2*enhanced,reduced=lean,large=2*lean,crowd=crowd)
    headers=[s for s in rows if s.startswith('REVIEW ')]
    insist(len(headers)==1 and {k:int(v) for k,v in fields(headers[0]).items()}==expected,'incorrect viewing profile')
    exercise=manifest.get('exercise',0)
    if exercise==1:insist(manifest['selection']=='Classic','wrong original families')
    if exercise==2:insist(manifest['selection'] in ('Classic','Sample'),'wrong regional group')
    ordered=[(a,s,item) for a,s in presets for item in subjects(exercise)]
    cases=[];timing={};record=None;last=0
    for idx,row in enumerate(rows):
        key=row.partition(' ')[0]
        insist(key not in ('FAIL','JOURNEY','TRAVEL','REJECT','PARCEL','STOP','ENTRY'),'mixed or failed rehearsal')
        if key not in ('PAIR','VIEW','CAPTURE','FRAME','EXERCISE','COMPARE','SCENE_MS'):continue
        label=row.split()[1];data=fields(row)
        if key=='PAIR':
            insist(record is None and len(cases)<len(ordered),'unfinished or extra case')
            act,seed,item=ordered[len(cases)]
            region,boss,plan=draw(seed,act,stage)
            name='R%02d-B%02d'%((act-1)*3+region,(act-1)*3+boss)
            if item:name+='-X%02d'%item
            insist(label==name and (int(data['seed']),int(data['chapter']),int(data['plan']))==(seed,act,plan),'draw')
            record=dict(name=name,act=act,seed=seed,plan=plan,takes={})
            if item:record['subject']=item
        elif key=='SCENE_MS':
            insist(label in ('road','arena') and label not in timing,'invalid measurement')
            timing[label]={k:float(v) for k,v in data.items()}
            m=timing[label]
            insist(m['samples']>0 and 0<m['p50']<=m['p95']<=m['peak'],'incoherent timing')
        else:
            insist(record is not None,'missing active view')
            if key=='FRAME':
                prefix=record['name']+'-'
                tags=cues(item,not cases,data['shape'])
                takes=record['takes']
                insist(len(takes)<len(tags) and label==prefix+tags[len(takes)],'missing or swapped image '+label)
                keyname=tags[len(takes)]
                insist(idx+2<len(rows) and rows[idx+1].startswith('CAPTURE '+label+' ') and
                       rows[idx+2].startswith('VIEW '+label+' '),'unmatched screenshot request')
                stamp=fields(rows[idx+1]);shown=fields(rows[idx+2])
                insist(int(stamp['frame'])>last and stamp['page']=='8','unexpected camera')
                last=int(stamp['frame'])
                signs=stage*3+37
                insist(shown['ground']=='1' and int(shown['actors'])==crowd and
                       shown['glyph']=='%d/%d'%(signs,signs) and int(shown['land'])==stage*10,'incomplete visual resources')
                if keyname=='trace':insist(int(shown['trace'])>=4,'no trace')
                if keyname=='omen':insist(int(shown['sign'])>=4 and float(shown['strength'])>=.68,'no moving sign')
                if keyname in ('prepare','closing','dodge','after') and 'companions' in shown:
                    insist(int(shown['companions'])==(15 if lean else 0),'wrong number of submitted summons')
                if keyname in ('prepare','closing','dodge','after') and not (2<=item<=5):
                    insist(int(data['zones'])>0 and float(data['inside'])>0,'no live threat')
                takes[keyname]=dict(label=label,age=int(data['age']),frame=last,seen=shown,state=data)
            elif key=='EXERCISE':
                insist(item and 'exercise' not in record and label==record['name'],'orphan or repeated exercise')
                record['exercise']=data
            elif key in ('CAPTURE','VIEW'):
                back=1 if key=='CAPTURE' else 2
                insist(idx>=back and rows[idx-back].startswith('FRAME '+label+' '),'orphan image')
            else:
                takes=record['takes']
                insist(label==record['name'] and list(takes)==cues(item,not cases,takes['prepare']['state']['shape']),'incomplete cue list')
                ages=[v['age'] for v in takes.values()]
                insist(ages==sorted(set(ages)) and takes['dodge']['age']+1==int(data['due'])==takes['impact']['age']-5
                       and float(data['damage'])>0 and float(data['afterDash'])==0,'no causal dodge comparison')
                if item:exercise_witness(record,data)
                else:insist(int(data['phase'])+14==takes['change']['age'] and
                            int(data['next'])==takes['after']['age'],'missing phase change')
                record['contact']=data;cases.append(record);record=None
    insist(len(cases)==len(ordered) and record is None and set(timing)==({'arena'} if exercise else {'arena','road'}),'unfinished study')
    insist('PASS Review cannot award a campaign victory' in rows and rows[-1].startswith('DONE ') and
           fields(rows[-1])['failed']=='0','unverified exit')
    return cases,timing

def report(name):
    folder=(SCENES/name).resolve()
    insist(folder.parent==SCENES.resolve() and re.fullmatch('[a-zA-Z0-9_-]+',name),'invalid case')
    game=folder/'Saved/BancEssai'
    meta=json.loads((folder/'Module.json').read_text('utf-8-sig'))
    rows=(game/'run.log').read_text('utf-8-sig').splitlines()
    if meta['editor']:
        module_bytes(meta['hash'])
        text=(folder/'UE.log').read_text('utf-8-sig')
        commands=[s.split('LogInit: Command Line: ',1)[1].split() for s in text.splitlines() if 'LogInit: Command Line: ' in s]
        insist(len(commands)==1 and 'LogExit: Exiting.' in text and 'Fatal error:' not in text and 'Assertion failed:' not in text,
               'unclean process')
        for flag,enabled in [('SkyTest',True),('ChapterScene',True),('LegacyMotion',meta['legacy']),('ArcPreview',preview_option(meta['hash'],meta['override'])),
                             ('ChapterStage=%d'%meta['override'],bool(meta['override'])),('View6=%d'%meta['view'],True),
                             ('Pairs6='+meta['pairs'],True),('SkyLang='+meta['lang'],True)]:
            insist(commands[0].count('-'+flag)==int(enabled),'inconsistent argument '+flag)
        expected=['-Exercise6=%d'%meta['exercise']] if meta.get('exercise') else []
        insist([f for f in commands[0] if f.startswith('-Exercise6=')]==expected,'wrong exercise')
        disabled=meta.get('noOcclusion',False)
        insist(('r.AllowOcclusionQueries 0,r.HZBOcclusion 0' in text)==disabled,'contradictory occlusion setting')
        if disabled:insist(meta['selection']=='One','diagnostic cannot validate the matrix')
        stages=re.findall(r'ChapterMotion rigs=(\d+)/(\d+) stage=(\d+)',text)
        n=meta['stage']
        insist((not stages if meta['legacy'] else stages==[(str(n*3),str(n*3),str(n))]),'wrong motion profile')
        marker='LogTemp: Display: SKY '
        engine=[s.split(marker,1)[1] for s in text.splitlines() if marker in s]
        insist(engine==rows,'contradictory commands between engine and local records')
    else:
        from ChapterPackage import check
        check(folder/'Windows.json',meta['hash'],meta['stage'],meta['version'])
        insist(meta['override']==0,'catalogue override forbidden in Windows')
    resources(rows,meta['stage'],0,meta['editor'],meta['legacy'])
    cases,times=director(rows,meta)
    evidence=[];seen=set();dark=[]
    for case in cases:
        for key,record in case['takes'].items():
            label=record['label']
            photo=png(game,label,(1600,900))
            if key in INITIAL+['trace','omen','prepare','after']:
                share=black_ratio(ROOT/photo['path'])
                photo['nearBlack']=share
                if share>.25:dark.append((label,share))
            record.update(photo)
            insist(label not in seen,'duplicate image')
            seen.add(label)
        evidence.append(case)
    insist(seen=={f.stem for f in game.glob('*.png')},'unexpected image files')
    return dict(case=name,scope='diagnostic' if meta.get('noOcclusion') else 'injected',manifest=meta,count=len(cases),pictures=len(seen),timing=times,
                nearBlackReview=dark,reviewed=False,images=evidence,
                log=hashlib.sha256((game/'run.log').read_bytes()).hexdigest())


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('case',nargs='?')
    parser.add_argument('--select',choices=('One','Classic','Sample','Others','All','New'))
    parser.add_argument('--stage',type=int,default=12)
    parser.add_argument('--record',action='store_true')
    args=parser.parse_args()
    if args.select:print(specification(args.stage,args.select))
    else:
        insist(args.case,'missing case')
        data=report(args.case)
        if args.record:
            with (SCENES/args.case/'Index.json').open('x',encoding='utf8') as out:
                json.dump(data,out,indent=2)
            print(json.dumps({k:v for k,v in data.items() if k!='images'}))
        else:print(json.dumps(data,indent=2))
