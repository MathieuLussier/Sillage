"""Offline motion review. Select only runs which actually submitted the requested body."""
import html
import json
from pathlib import Path
import os

import MotionMatrix as matrix


def gallery():
    folder = matrix.LOCAL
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
        demo = folder / ("HeroAudit/profiles-all.mp4" if hero else "FauneAudit/Bestiaire.mp4")
        video = cases.get((row.scene, "profile_ab"))
        profile = cases.get((row.scene, "profile"))
        movie = video[0] if video else profile[0].with_suffix(".mp4") if profile else None
        data.append({
            "key": row.key, "name": row.title, "index": i, "grid": [3, 3] if hero else [8, 5],
            "source": relative(demo), "sheet": relative(path.with_suffix(".jpg")),
            "compare": relative(movie) if movie and movie.is_file() else "", "paired": bool(video),
            "trace": relative(path.with_suffix(".csv"))
        })
    if not data:
        raise RuntimeError("Aucune planche de jeu avec une pose confirmée")
    options = "".join(f'<option value="{i}">{html.escape(d["key"]+" · "+d["name"])}</option>'
                      for i, d in enumerate(data))
    payload = json.dumps(data, ensure_ascii=False).replace("<", "\\u003c")
    page = TEMPLATE.replace("@OPTIONS@", options).replace("@DATA@", payload)
    (folder / "Galerie.html").write_text(page, encoding="utf-8")
    print(f"Galerie hors ligne · {len(data)} usages · {len({d['index'] for d in data if d['grid'][0]==8})} corps hors héros")


TEMPLATE = """<!doctype html><html lang="fr"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Sillage · Mouvement</title>
<style>
*{box-sizing:border-box}body{background:#0d141f;color:#fff1d4;font:16px/1.55 system-ui;margin:0 auto;max-width:1500px;padding:3vw}
main,nav{display:flex;gap:1.5rem;align-items:flex-start}nav{align-items:center;flex-wrap:wrap;padding-bottom:1.3rem;border-bottom:1px solid #77603d}
h1{font:clamp(2rem,4vw,4rem) Georgia;margin:0 auto 0 0}h2{font:1.4rem Georgia;color:#ecc884}
aside{flex:1;min-width:220px}article{flex:3}select,button,a{color:#8de8db;font:inherit}
select,button{background:#162430;padding:.5em .8em;border:1px solid #49766f;max-width:100%}
img,video{width:100%;display:block}.cell{aspect-ratio:1;overflow:hidden;background:#212c3f}
p{color:#c6c9ce}small{color:#ecc884}a:focus,button:focus,select:focus{outline:2px solid gold}
@media(max-width:790px){main{display:block}.cell{max-width:320px}nav{gap:.5em}}
</style>
<small>ACTE I &nbsp; / &nbsp; ALPHA.16</small>
<nav><h1>Sillage</h1><select aria-label="Personnage ou variante" id="case">@OPTIONS@</select>
<button id="play">Pause</button></nav>
<main><aside><h2>Source Blender</h2><div class="cell"><video id="model" loop muted playsinline></video></div>
<p>Action de l’armature de base, à vitesse réelle. Le jeu adapte le geste aux déplacements et au combat.</p>
<a id="csv">Ouvrir la trace des événements</a></aside>
<article><h2 id="heading" aria-live="polite"></h2><a id="link"><img id="sheet" alt="Douze vues de la scène Unreal"></a>
<p>De gauche à droite, puis de haut en bas. La caméra alterne entre la vue du jeu et le profil quand la scène le permet. Ces images sont des instants distincts. Cliquer pour les agrandir.</p>
<section id="ab"><h2 id="legend">Ancien rendu à gauche · nouveau à droite</h2>
<video id="movie" controls preload="metadata" playsinline></video></section></article></main>
<script>
const data=@DATA@, el=id=>document.getElementById(id), selector=el('case'), model=el('model');
let playing=!matchMedia('(prefers-reduced-motion: reduce)').matches;
function toggle(){
  el('play').textContent=playing?'Pause':'Lire';
  if(playing)model.play().catch(()=>{});else model.pause();
}
function show(){
  const d=data[Number(selector.value)], [x,y]=d.grid, col=d.index%x, row=Math.floor(d.index/x);
  model.parentElement.style.aspectRatio=x===3?'8 / 7':'60 / 59';
  model.style.width=x*100+'%';
  model.style.height=y*100+'%';
  model.style.transform='translate('+(-col*100/x)+'%,'+(-row*100/y)+'%)';
  model.style.objectFit='fill';
  if(model.getAttribute('src')!==d.source)model.src=d.source;
  model.currentTime=0;
  toggle();
  el('heading').textContent=d.name+' · Windows';
  el('sheet').src=el('link').href=d.sheet;
  el('csv').href=d.trace;
  el('movie').pause();
  el('ab').hidden=!d.compare;
  el('legend').textContent=d.paired?'Ancien rendu à gauche · nouveau à droite':'Profil animé · Windows';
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
