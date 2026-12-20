"""Offline motion review. Select only runs which actually submitted the requested body."""
import html
import json
from pathlib import Path
import os

import MotionMatrix as matrix
from HeroSources import SCENES,frames,AXES,CONTACTS
from MotionEvidence import digest,current


def source_take(folder, i):
    fps=60 if i in (2,5) else 30
    root=folder/('Blender60' if fps==60 else 'Blender')/f'hero{i}'
    movie=root/'Profil.mp4'
    report=json.loads((root/'Prise.json').read_text(encoding='utf8'))
    original=json.loads((matrix.ROOT/f'Art/Heroes/hero{i}.json').read_text(encoding='utf8'))
    expected={key:n*(fps//30) for key,n in frames(i).items()}
    if (report['source']!=original['sha256'] or report['source']!=digest(matrix.ROOT/'Art'/SCENES[i])
            or report['clip']!=digest(movie) or report['fps']!=fps
            or len(report['actions'])!=len(expected)
            or {a['name']:a['span'] for a in report['actions']}!=expected):
        raise ValueError(f"Profil Blender périmé ou incomplet · {i}")
    n=0
    for act in report['actions']:
        if act['start']!=n:
            raise ValueError(f"Geste décalé · {i}")
        act['contacts'] = [int((source-1)*(fps//30)) for source in (AXES if i==5 else CONTACTS).get(act['name'],())]
        if any(at<0 or at>=act['span'] for at in act['contacts']):
            raise ValueError(f'Contact hors film · {i}')
        n+=act['span']
    if n!=report['frames']:
        raise ValueError(f"Durée de lecture · {i}")
    return movie,report['actions'],fps


def gallery():
    folder = matrix.LOCAL
    folder.mkdir(parents=True,exist_ok=True)
    catalog = json.loads((matrix.ROOT / "Art/CreatureCatalog.json").read_text(encoding="utf-8"))
    cases, _, _ = matrix.traces()
    data = []

    def relative(path):
        if not path.is_file():
            raise FileNotFoundError(path)
        return Path(os.path.relpath(path, folder)).as_posix()

    for row in matrix.roster():
        if not matrix.applied(row, cases)[0] or (row.scene, "batch") not in cases:
            continue
        path, signals, _ = cases[row.scene, "batch"]
        if not matrix.applied(row, {(row.scene, "batch"): (path, signals, "")})[0]:
            continue
        hero = row.model.startswith("hero")
        i = int(row.model[4:]) if hero else list(catalog).index(row.model)
        if hero:
            demo,gestures,fps=source_take(folder,i)
        else:
            demo,gestures,fps=matrix.HISTORY/"FauneAudit/Bestiaire.mp4",[],30
        # A familiar shares H8's fixture, but that is not a solo movie of the familiar.
        profile = cases.get((row.scene,"profile"))
        if profile and not matrix.applied(row,{(row.scene,"profile"):profile})[0]:
            profile=None
        video = cases.get((row.scene,"profile_ab")) if profile and row.key!="Wisp" else None
        if row.key=="Wisp":
            profile=None
        movie = video[0] if video else profile[0].with_suffix(".mp4") if profile else None
        data.append({
            "key": row.key, "name": row.title, "index": 0 if hero else i, "grid": [1, 1] if hero else [8, 5],
            "gestures":gestures, "fps":fps, "uv":[relative(demo.parent/f"UV-{k}.png") for k in ("idle","run","attack")] if hero else [],
            "source": relative(demo), "sheet": relative(path.with_suffix(".jpg")),
            "compare": relative(movie) if movie and movie.is_file() else "", "paired": bool(video),
            "trace": relative(path.with_suffix(".csv"))
        })
    if not data:
        raise RuntimeError("Aucune planche de jeu avec une pose confirmée")
    options = "".join(f'<option value="{i}">{html.escape(d["key"]+" · "+d["name"])}</option>'
                      for i, d in enumerate(data))
    payload = json.dumps(data, ensure_ascii=False).replace("<", "\\u003c")
    page = TEMPLATE.replace("@VERSION@",html.escape(current()[0])).replace("@OPTIONS@", options).replace("@DATA@", payload)
    (folder / "Galerie.html").write_text(page, encoding="utf-8")
    print(f"Galerie hors ligne · {len(data)} usages · {len({d['index'] for d in data if d['grid'][0]==8})} corps hors héros")


TEMPLATE = """<!doctype html><html lang="fr"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Sillage · Mouvement</title>
<style>
*{box-sizing:border-box}body{background:#0d141f;color:#fff1d4;font:16px/1.55 system-ui;margin:0 auto;max-width:1500px;padding:3vw}
main,nav{display:flex;gap:1.5rem;align-items:flex-start}nav{align-items:center;flex-wrap:wrap;padding-bottom:1.3rem;border-bottom:1px solid #77603d}
h1{font:clamp(2rem,4vw,4rem) Georgia;margin:0 auto 0 0}h2{font:1.4rem Georgia;color:#ecc884}
aside{flex:1.45;min-width:240px}article{flex:3;min-width:0}select,button,a{color:#8de8db;font:inherit}
select,button{background:#162430;padding:.5em .8em;border:1px solid #49766f;max-width:100%}
img,video{width:100%;display:block}.cell{aspect-ratio:1;overflow:hidden;background:#212c3f}
summary{color:#f6cf83;margin:14px 0;cursor:pointer}#tiles{display:grid;grid-template-columns:repeat(3,1fr);gap:4px}
#gestures{margin:.8em 0}#gestures select{margin:.3em 0}#stamp{font-variant-numeric:tabular-nums}
p{color:#c6c9ce}small{color:#ecc884}a:focus,button:focus,select:focus{outline:2px solid gold}
@media(max-width:790px){main{display:block}.cell{max-width:320px}nav{gap:.5em}}
</style>
<small>ACTE I &nbsp; / &nbsp; @VERSION@</small>
<nav><h1>Sillage</h1><select aria-label="Personnage ou variante" id="case">@OPTIONS@</select>
<button id="play">Pause</button></nav>
<main><aside><h2>Source Blender</h2><div class="cell"><video id="model" loop muted playsinline></video></div>
<div id="gestures">
<label for="move">Geste dans la scène source</label><br><select id="move"></select>
<p id="stamp"></p>
<button id="prev" aria-label="Image source précédente">− 1</button>
<button id="next" aria-label="Image source suivante">+ 1</button>
<button id="contact">Contact suivant</button>
<details><summary>Damier du repos, de la course et de l’attaque</summary><div id="tiles"></div></details>
</div>
<p>Les actions de la scène sont lues à vitesse réelle, l’une après l’autre. Le jeu adapte le geste aux déplacements et au combat. Les deux vidéos ont des chronologies distinctes.</p>
<a id="csv">Ouvrir la trace des événements</a></aside>
<article><h2 id="heading" aria-live="polite"></h2><a id="link"><img id="sheet" alt="Douze vues de la scène Unreal"></a>
<p>De gauche à droite, puis de haut en bas. La caméra alterne entre la vue du jeu et le profil quand la scène le permet. Ces images sont des instants distincts. Cliquer pour les agrandir.</p>
<section id="ab"><h2 id="legend">Pivots à gauche · articulations à droite</h2>
<video id="movie" controls preload="metadata" playsinline></video></section></article></main>
<script>
const data=@DATA@, el=id=>document.getElementById(id), selector=el('case'), model=el('model');
let moves=[],fps=30,playing=!matchMedia('(prefers-reduced-motion: reduce)').matches;
function toggle(){
  el('play').textContent=playing?'Pause':'Lire';
  if(playing)model.play().catch(()=>{});else model.pause();
}
function progress(){
  if(!moves.length)return;
  const frame=Math.floor(model.currentTime*fps+.0001);
  let i=moves.findIndex(m=>m.start+m.span>frame);
  if(i<0)i=moves.length-1;
  const current=moves[i];
  if(document.activeElement!==el('move'))el('move').selectedIndex=i;
  const source=1+(frame-current.start)*30/fps;
  const at=current.contacts.indexOf(frame-current.start);
  const number=at===-1?'':' · contact '+(at+1)+'/'+current.contacts.length;
  el('contact').disabled=!current.contacts.length;
  el('stamp').textContent=current.label+' · image Blender '+source.toLocaleString('fr')+number+' · '+fps+' i/s';
  el('prev').textContent=fps===60?'− ½':'− 1';
  el('next').textContent=fps===60?'+ ½':'+ 1';
}
function step(k){
  playing=false;toggle();
  const end=moves[moves.length-1];
  const last=end.start+end.span-1;
  const n=Math.max(0,Math.min(last,Math.floor(model.currentTime*fps+.0001)+k));
  model.currentTime=n/fps;
  progress();
}
el('contact').onclick=()=>{
  const now=Math.floor(model.currentTime*fps+.0001);
  const action=moves.find(m=>m.start+m.span>now);
  if(!action || !action.contacts.length)return;
  const next=action.contacts.find(n=>action.start+n>now)??action.contacts[0];
  step(action.start+next-now);
};
el('prev').onclick=()=>step(-1);
el('next').onclick=()=>step(1);
el('move').onchange=()=>{model.currentTime=moves[el('move').selectedIndex].start/fps;progress()};
model.ontimeupdate=progress;
model.onseeked=progress;
function show(){
  const d=data[Number(selector.value)], [x,y]=d.grid, col=d.index%x, row=Math.floor(d.index/x);
  moves=d.gestures;fps=d.fps;
  el('gestures').hidden=!moves.length;
  el('move').replaceChildren(...moves.map(m=>new Option(m.label,m.name)));
  el('tiles').replaceChildren(...d.uv.map((path,i)=>{
    const a=document.createElement('a'),img=document.createElement('img');
    a.target='_blank';a.rel='noopener';a.href=img.src=path;
    img.alt=['Repos','Course','Attaque'][i]+' · damier';
    a.append(img);return a;
  }));
  model.parentElement.style.aspectRatio=x===1?'1':'60 / 59';
  model.style.width=x*100+'%';
  model.style.height=y*100+'%';
  model.style.transform='translate('+(-col*100/x)+'%,'+(-row*100/y)+'%)';
  model.style.objectFit='fill';
  if(model.getAttribute('src')!==d.source)model.src=d.source;
  model.currentTime=0;
  progress();
  toggle();
  el('heading').textContent=d.name+' · Windows';
  el('sheet').src=el('link').href=d.sheet;
  el('csv').href=d.trace;
  el('movie').pause();
  el('movie').volume=.45;
  el('ab').hidden=!d.compare;
  el('legend').textContent=d.paired?'Pivots à gauche · articulations à droite':'Profil animé · Windows';
  if(d.compare)el('movie').src=d.compare;else el('movie').removeAttribute('src');
  location.hash=d.key;
}
el('play').onclick=()=>{playing=!playing;toggle()};
selector.onchange=show;
selector.value=Math.max(0,data.findIndex(d=>d.key===(location.hash.slice(1)||'H8')));
show();
</script></html>"""


if __name__ == "__main__":
    gallery()
