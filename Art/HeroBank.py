"""Admettre seulement les exports individuels validés. Les sources restent intactes."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import tempfile

from HeroSources import ART, SCENES, PARTS, frames, sample_count

ROOT=ART.parent

def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def require(ok,message):
    if not ok:
        raise ValueError(message)

def paths(i):
    code=f'hero{i}'
    return (f'Art/Rigs/{code}.tri', f'Art/Rigs/{code}.parts',
            f'Content/Motions/{code}.pose', f'Content/Motions/{code}.sole',
            f'Content/Atelier/{code}.png')+(('Art/Heroes/Veille.png','Content/Atelier/Banniere.png','Content/Atelier/Citadelle.png') if i==0 else ())

def read_record(i,stage=None):
    code=f'hero{i}'
    index=ROOT/'Art'/'Heroes'/(code+'.json')
    manifest=stage/(code+'.json') if stage else index
    bank=stage or ROOT
    data=json.loads(manifest.read_text(encoding='utf8'))
    sig=digest(ART/SCENES[i])
    require(data['source']==SCENES[i] and data['sha256']==sig, f'{code} source modifiée depuis son export')
    require(data['samples']=={k:sample_count(i,k) for k in frames(i)}, f'{code} actions ou cadence incorrectes')
    require(set(paths(i))==set(data['outputs']), f'{code} liste des fichiers incohérente')
    for rel in paths(i):
        path=bank/rel
        require(path.resolve().is_relative_to(bank) and digest(path)==data['outputs'][rel], f'{rel} différent de la scène')
    portrait=bank/paths(i)[4]
    png=portrait.read_bytes()
    require(png[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack_from('>IIBB',png,16)==(780,780,8,6),
            f'{portrait} format RGBA incorrect')
    x,y,x2,y2=data['portrait']['bounds']
    require(.044<x<x2<.956 and .187<y<y2<.891,f'{code} portrait hors cadre')
    if stage:
        audit=json.loads((stage/'Verification'/(code+'.json')).read_text(encoding='utf8'))
        require(audit['sha256']==sig and audit['samples']==sum(data['samples'].values()) and
                audit['faces']==sum(data['legacy'].values()) and set(audit['actions'])==set(frames(i)),
                f'{code} relecture incompatible')
        data['verification']={k:v for k,v in audit.items() if k not in ('sha256','actions')}
    audit=data['verification']
    require(audit['skin_mm']<.05 and max(audit['drift_mm'],audit['vertical_mm'])<.04 and
            audit['grip_mm']<(2 if i==2 else .05) and audit['floor_mm']>-.1,
            f'{code} déformation ou appui hors tolérance')
    return index,data

def install(p,content):
    p.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(delete=False,dir=p.parent) as f:
        f.write(content)
    Path(f.name).replace(p)


def under_local(stage):
    stage=stage.resolve(strict=True)
    require((ROOT/'Local').resolve() in stage.parents,'Dossier de préparation hors Local')
    return stage

def resources(i):
    return tuple(f'Content/Fleet/{k}{i}.uasset' for k in (*PARTS,'P_hero'))

def fingerprint(path):
    require(path.resolve().is_relative_to(ROOT) and not path.is_symlink(), f'Destination inattendue {path}')
    return digest(path) if path.exists() else None

def receipt():
    return ROOT/'Art/Heroes/Unreal.json'

def bindings():
    return json.loads(receipt().read_text(encoding='utf8'))

def captured(heroes):
    return {rel:fingerprint(ROOT/rel) for i in heroes for rel in (*paths(i)[:3],*resources(i))}

def protect_assets(previous,i):
    # Manual changes to an Unreal asset are never overwritten by a Blender
    # export. A missing generated file, unlike a modified one, can be rebuilt.
    for rel in resources(i):
        current=fingerprint(ROOT/rel)
        require(current is None or current==previous.get(rel),
                f'{rel} différent de la dernière relecture Unreal. Copie de travail conservée.')

def backup(stage,folder,files):
    target=stage/folder
    target.mkdir()
    for p,expected in files.items():
        if expected is None:continue
        prev=target/p.relative_to(ROOT)
        prev.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(p,prev)
        require(digest(prev)==expected,f'Copie de sécurité incomplète ou modification concurrente de {p}')

def plan_bake(stage,heroes,rebuild):
    stage=under_local(stage)
    previous=bindings()
    snapshot=captured(heroes)
    mask=0
    for i in heroes:
        protect_assets(previous,i)
        if rebuild or any(not snapshot[rel] or snapshot[rel]!=previous.get(rel)
                          for rel in (*paths(i)[:3],*resources(i))):
            mask|=1<<i
    if mask:
        held={ROOT/rel:snapshot[rel] for i in heroes if mask&(1<<i) for rel in resources(i)}
        held[receipt()]=digest(receipt())
        backup(stage,'BeforeBake',held)
        plan={'mask':mask,'receipt':held[receipt()],'snapshot':snapshot}
        (stage/'BakePlan.json').write_text(json.dumps(plan,indent=2),encoding='utf8')
    (stage/'HeroMask.txt').write_text(str(mask),encoding='ascii')
    print('Masque de cuisson après vérification des ressources',mask)

def verified_bake(stage):
    # Called only after a full commandlet readback. Preserve the other heroes'
    # records and reject all drift between export and import.
    stage=under_local(stage)
    plan=json.loads((stage/'BakePlan.json').read_text(encoding='utf8'))
    require(digest(receipt())==plan['receipt'],'Autre cuisson enregistrée entre-temps')
    current=bindings()
    for i in range(len(SCENES)):
        if not (plan['mask']&(1<<i)):continue
        read_record(i)
        data=captured([i])
        for rel in paths(i)[:3]:
            require(data[rel] and data[rel]==plan['snapshot'][rel],f'{rel} a changé pendant la cuisson')
        require(all(data.values()),f'Ressource absente pour hero{i}')
        current.update(data)
    record_bake(current)

def record_bake(data):
    require(all(data.values()) and len(data)==9*len(SCENES),'Relecture des neuf ensembles incomplète')
    content=(json.dumps(data,sort_keys=True,indent=2)+'\n').encode()
    if not receipt().exists() or receipt().read_bytes()!=content:install(receipt(),content)

def check_bake(heroes):
    # The baked bank still provides the H7 mixer, but its old surface and
    # portrait alone are no longer sufficient for the packaged game.
    if 7 in heroes:
        surface=ROOT/'Content/Motions/hero7.vr3'
        portrait=ROOT/'Content/Atelier/Reaper.png'
        require(surface.is_file() and portrait.is_file(), 'Faucheur R3 absent de Motions ou Atelier')
        with surface.open('rb') as f:
            magic,n,cloth,joints,faces,edges,*clips=struct.unpack('<4s5I11I',f.read(68))
        expected=68+17*n+12*faces+8*edges+sum(clips)*(32*joints+6*cloth)
        require(magic==b'VR03' and cloth==15*145+224 and edges==0 and min(clips)>=2 and surface.stat().st_size==expected,
                'Export du Faucheur R3 incomplet')
        with portrait.open('rb') as f:
            png=f.read(24)
        require(png[:8]==b'\x89PNG\r\n\x1a\n' and png[16:24]==struct.pack('>II',780,780),
                'Portrait du Faucheur R3 incompatible')
    previous=bindings()
    for rel,value in captured(heroes).items():
        require(value is not None and value==previous.get(rel), f'{rel} ne correspond pas à la dernière relecture')

def apply(stage,heroes):
    stage=under_local(stage)
    previous=bindings()
    writes={}
    before={}
    for i in heroes:
        index,data=read_record(i,stage)
        protect_assets(previous,i)
        held=fingerprint(index)
        old=json.loads(index.read_text(encoding='utf8')) if held else {}
        for rel in paths(i):
            p=ROOT/rel
            current=fingerprint(p)
            if current!=data['outputs'][rel]:
                require(current is None or current==old.get('outputs',{}).get(rel),
                        f'{rel} retouché depuis le dernier export. Copie de travail conservée.')
                content=(stage/rel).read_bytes()
                require(hashlib.sha256(content).hexdigest()==data['outputs'][rel],f'{rel} a changé en préparation')
                writes[p]=content
                before[p]=current
        # The private report is sufficient to match a packaged body to
        # its source. Large per-frame logs remain under Local.
        report=(json.dumps(data,ensure_ascii=False,indent=2,sort_keys=True)+'\n').encode()
        if held!=hashlib.sha256(report).hexdigest():
            writes[index]=report
            before[index]=held
    if writes:
        backup(stage,'BeforeInstall',before)
        for i in heroes:read_record(i,stage)
        saved=[]
        try:
            for p,data in writes.items():
                require(fingerprint(p)==before[p],f'{p} a changé pendant la préparation')
                install(p,data)
                saved.append(p)
            for i in heroes:read_record(i)
        except Exception:
            for p in reversed(saved):
                if fingerprint(p)!=hashlib.sha256(writes[p]).hexdigest():continue
                if before[p] is None:p.unlink()
                else:install(p,(stage/'BeforeInstall'/p.relative_to(ROOT)).read_bytes())
            raise
    print(f'{len(writes)} sorties actualisées')

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--apply',type=Path)
    p.add_argument('--plan-bake',type=Path)
    p.add_argument('--rebuild',action='store_true')
    p.add_argument('--check-bake',action='store_true')
    p.add_argument('--heroes',type=int,nargs='+',choices=range(9),default=list(range(9)))
    a=p.parse_args()
    if a.apply:apply(a.apply,a.heroes)
    if a.check_bake:check_bake(a.heroes)
    for i in a.heroes:
        _,data=read_record(i)
        v=data['verification']
        print('OK',i,data['source'],v['bones'],'os',v['faces'],'triangles',len(data['samples']),'actions',v['samples'],'poses')
    if a.plan_bake:plan_bake(a.plan_bake,a.heroes,a.rebuild)

if __name__=='__main__':main()
