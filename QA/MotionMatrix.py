"""Regenerate the animation register from local evidence, without grading art by file count."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import sys
from dataclasses import dataclass
from urllib.parse import quote

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"QA"))
import MotionEvidence
sys.path.insert(0, str(ROOT/"Art"))
from HeroSources import SCENES, frames as hero_frames, sample_count
DOC = ROOT / "docs/animations"
HISTORY = ROOT / "Local/A16"
LOCAL = ROOT / "Local/MotionMatrix" / MotionEvidence.current()[0]
SRC = ROOT / "Source/Sillage"
BOOK = DOC / "VALIDATIONS.json"
CRITERIA = ("os", "articulations", "poids", "actions", "tissu", "uv")
LABELS = ("Os", "Articulations", "Poids", "Actions Blender", "Tissus", "UV et peinture")
CODES = ([f"hero{i}" for i in range(9)] + [f"foe{i}" for i in range(25)] + ["regent"]
         + [f"breed{i}" for i in range(1, 9)] + ["ironmask", "rook", "moth", "toad", "crow", "wisp"])
GAITS = {"biped":"bipède", "trot":"quatre appuis", "crawl":"reptation", "float":"lévitation",
         "fly":"vol", "hop":"saut", "hover":"suspension"}
HANDS = ["lame et écu","hache et épaulières","arc et corde","bâton et orbes","marteau et halo",
         "deux haches alternées","trident et éclats","faux à deux mains, robe cosmique","sceptre et crâne"]
BREEDS = [
    ("Crabe", "dérouler le câble, pincer, réarmer"),
    ("Gueule des eaux", "charger, freiner, fermer la mâchoire"),
    ("Essaim", "battre des ailes, converger et se disperser"),
    ("Chêne du marais", "lever les bras, marteler, changer de fourche"),
    ("Chanteuse", "lever la cloche, protéger la meute, tirer"),
    ("Raccommodeur", "récupérer les côtes et les transférer"),
    ("Crapaud de chasse","bondir, atterrir, laisser une flaque"),
    ("Traqueur","contourner et fondre sur la proie")]
ADDS = ["explosion","vol de vie","mines latérales","déplacement annoncé","protection","drain",
        "magnétisme historique","renforts à la mort"]
CAPES = {0,1,2,8,11,13,14,17,19,20,22,24}


def link(label, path):
    file = ROOT / path
    if file.is_file() or file.is_dir():
        return f"[{label}](../../{quote(file.relative_to(ROOT).as_posix())})"
    return ""


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


@dataclass(frozen=True)
class Row:
    key: str
    model: str
    title: str
    usage: str
    action: str
    original: str
    cloth: bool
    scene: str = ""
    source: str = "WindStage.cpp"


def roster():
    game = (SRC / "Flight.cpp").read_text(encoding="utf-8")
    lore = (SRC / "Chronicle.inl").read_text(encoding="utf-8")

    def terms(name, text=game, raw=False):
        table = re.search(name + r"\[\]\s*=\s*\{(.*?)\};", text, re.S)[1]
        return re.findall(r'"([^"]+)"' if raw else r'\{"([^"]+)"', table)

    heroes, skills, powers = (terms(k) for k in ("Pilots", "Skills", "Powers"))
    enemy = terms("Types", raw=True)
    acts = terms("Creatures", lore)
    require(len(heroes)==len(skills)==len(powers)==9 and len(acts)==len(enemy)==25, "catalogue de combat")
    for i, name in enumerate(heroes):
        yield Row(f"H{i}",f"hero{i}",name,"partie, menu, camp et victoire",
                  f"{HANDS[i]}, {powers[i]}, {skills[i]}",
                  "cinq pièces rigides, semelle entraînée par la hanche",True,f"H{i}")
    for i, name in enumerate(enemy):
        part = "ordinaire"
        if i in (7,8,9,10,12,13,14):
            part = "ordinaire ou tête de formation"
        if i==11:
            part = "sentinelle du deuxième relais"
        if i==15:
            part = "capitaine du troisième relais"
        if i in (16,17,18):
            part = "gardien de détour"
        if i==19 or i>20:
            part = "bestiaire et rencontres historiques"
        if i==20:
            part = "bestiaire, corps historique hors combat"
        issue = "corps rigide"
        if i in (0,2):
            issue = "genoux calculés, bras découpés, arrêt hors mesure"
        elif i in (4,6,18):
            issue = "deux groupes pour quatre pattes"
        elif i in (1,5,7,9,10,11,15,16,17):
            issue = "bras entiers pivotés à l’épaule"
        elif i==21:
            issue = "trois cous solidaires"
        elif i==23:
            issue = "ailes et queue solidaires"
        yield Row(f"F{i}", f"foe{i}", name,part,
                  acts[i] if i!=20 else "examen du profil, présentation",
                  issue,i in CAPES, f"F{i}" if i!=20 else "Bestiary20")
    yield Row("Regent","regent","Régent","type 20 vivant, arrivée et combat",
              "couronne, incantation, phase II, convocation","bras rigides, compteur remis à zéro",True,"F20","Heraldry.inl")
    yield Row("Legion","foe0","Légion","alliée du Nécromancien",
              "formation, attaque, rappel, sacrifice","jambe reconstruite, arrêt hors mesure",True,"Legion","CombatWorld.inl")
    yield Row("Echo","foe0","Écho","allié des neuf classes",
              "réutilisation de case, attaque courte, extinction","risque de fusion entre deux durées de vie",True,"Echo","ResonantCombat.inl")
    for i, title in enumerate(("Soldat du Régent","Sentinelle du Régent")):
        key = ("Crown","Sentinel")[i]
        yield Row(key,"foe0",title,"type 0 phase 1",
                  "sortie de terre, " + ("lame" if not i else "grandes épaules et tir verrouillé"),
                  "apparition monobloc", True,key,"FenRulers.inl")
    for i, action in ((0,"cortège et ruines"),(1,"renfort de lanciers"),(4,"meute du Faucheur"),
                      (5,"garde de renfort"),(6,"division, Fossoyeur, Roi des rats"),
                      (10,"renfort du Haut prêtre"),(12,"renfort du Roi-liche")):
        yield Row(f"Spawn{i}",f"foe{i}",enemy[i],"invocation hostile, selon rencontre ou ancienne règle",
                  f"{action}, {acts[i].lower()}","réemploi du corps de base", i in CAPES,f"Spawn{i}","Flight.cpp")
    yield Row("Lantern","ironmask","Porte-lanterne","type 6 phase 1","pas, braise puis projectile",
              "masque et bâton en primitives",True,"Lantern","FenCreatures.inl")
    for i,(title,action) in enumerate(BREEDS,1):
        yield Row(f"Breed{i}",f"breed{i}",title,f"marais, variante {i}",action,
                  "assemblage de pièces pilotées en code",i in (5,6),f"Breed{i}","FenCreatures.inl")
    for i in (16,17,18):
        for breed,detail in ((9,"ronces"),(10,"givre")):
            key = f"F{i}B{breed}"
            yield Row(key,f"foe{i}",f"{enemy[i]} · {detail}","couronne de gardien",
                      acts[i]+", annonce propre à la couronne","surcouche mobile indépendante",i in CAPES,key,"FenRulers.inl")
    for i, name in enumerate(ADDS):
        base = 4 if i==1 else 5 if i==3 else 0
        key = f"Elite{i}"
        yield Row(key,f"foe{base}",f"Marque {i} · {name}",
                  "rang, exemple "+enemy[base] if i<6 else "ancienne table, base variable",
                  "annonce et marqueur au-dessus du corps","effet superposé à la silhouette",
                  base in CAPES,key,"FenHunt.inl" if i<6 else "Flight.cpp")
    for i in (14,12,5):
        yield Row(f"Fallen{i}",f"foe{i}","Champion déchu · "+enemy[i],"événement",
                  "couronne, garde, "+acts[i].lower(),"taille, barrière et marqueur distincts",i in CAPES,f"Fallen{i}","Encounters.inl")
    for key, model, title, usage, action, source, scene in [
        ("Crow","crow","Corbeau des berges","vivant","perchoir, envol, retour","LivingFen.inl",""),
        ("Rook","rook","Corbeau du cortège","arrivée du Régent","envol radial","Marches.inl","Entrance"),
        ("Toad","toad","Crapaud des berges","vivant","immobilité, fuite, entrée dans l’eau","LivingFen.inl",""),
        ("Moth","moth","Papillon des lanternes","rive","vol autour du feu","Marches.inl",""),
        ("Wings","moth","Papillon des berges","points lumineux","orbite et battements","LivingFen.inl",""),
        ("Wisp","wisp","Crâne familier","épaule du Nécromancien","suspension, suivi de la main et du ruban","Heraldry.inl","H8")]:
        yield Row(key,model,title,usage,action,"éléments indépendants",False,("Rook" if key=="Rook" else scene or key),source)


def inspect(code, catalog):
    """Read the same contracts as MotionSkin and MotionBake. Never infer a visual pass."""
    base = ROOT / "Content/Motions"
    files = [ROOT/f"Art/Rigs/{code}.tri", base/f"{code}.pose", base/f"{code}.sole"]
    mesh = ROOT/f"Content/Fleet/P_{code}.uasset"
    result = dict(ok=False, mesh=mesh.is_file(), files=files, source=mesh, sign="", note="")
    try:
        geo, data, contacts = [p.read_bytes() for p in files]
        magic,n,clips,faces,floor = struct.unpack_from("<4sIIIf",data)
        require(magic==b"SKA1" and 1<=n<=64 and 1<=clips<=(12 if code=="hero5" else 11) and math.isfinite(floor),"entête de pose")
        require(geo[:12]==struct.pack("<4sII",b"SKM1",n,faces) and len(geo)==12+128*faces and faces, "géométrie")
        bones=[]
        for j in range(n):
            name,parent,*coords=struct.unpack_from("<48si6f",data,20+76*j)
            name=name.split(b"\0")[0].decode()
            require(-1<=parent<j and name and name not in bones and all(map(math.isfinite,coords)), "hiérarchie")
            bones.append(name)
        offset=20+76*n
        actions=[]
        for _ in range(clips):
            key,frames,duration=struct.unpack_from("<24sIf",data,offset)
            name=key.split(b"\0")[0].decode()
            require(name and name not in actions and 2<=frames<=(121 if code.startswith("hero") else 49) and duration>0, "action")
            if code.startswith("hero"):
                span=hero_frames(int(code[-1])).get(name,0)
                require(span and abs(duration-span/30)<.00001 and frames==sample_count(int(code[-1]),name),
                        f"{code} {name} cadence inattendue")
            offset+=32+40*n*frames
            actions.append(name)
        require(offset==len(data), "taille des clips")
        walk,run,m=struct.unpack_from("<2fI",contacts)
        require(m<=8 and len(contacts)==12+m*28+(40 if code=="hero2" else 0), "taille des marqueurs")
        if code=="hero2":
            marker,*values=struct.unpack_from("<4s9f",contacts,12+m*28)
            require(marker==b"BOW1" and all(map(math.isfinite,values)) and
                    .5<math.dist(values[:3],values[3:6])<2,"encoche, pointe et corde")
        feet=[]
        for k in range(m):
            ix,*coords=struct.unpack_from("<i6f",contacts,12+k*28)
            require(0<=ix<n and all(map(math.isfinite,coords)), "semelle")
            feet.append(bones[ix])
        if code.startswith("hero"):
            index=int(code[-1])
            partition=(ROOT/f"Art/Rigs/{code}.parts").read_bytes()
            require(len(partition)==faces and set(partition)==set(range(5)), "découpe de repli")
            require(set(actions)==set(hero_frames(index)) and feet==["foot.L","foot.R"], "actions ou appuis du héros")
            portrait=ROOT/"Content/Atelier"/("Reaper.png" if index==7 else f"{code}.png")
            require((ROOT/"Art"/SCENES[index]).is_file() and portrait.is_file(), "scène ou portrait absent")
            if index==7:require((ROOT/"Content/Motions/hero7.vr3").is_file(),"surface du Faucheur absente")
        else:
            row=catalog[code]
            require(set(row["bones"])==set(bones) and row["triangles"]==faces and set(row["actions"])==set(actions)
                    and row["feet"]==feet, "catalogue périmé")
        blended=0
        for j in range(faces):
            for k in range(3):
                v=struct.unpack_from("<5f4B4f",geo,20+j*128+k*40)
                require(all(map(math.isfinite,v)) and max(v[5:9])<n and abs(sum(v[9:])-1)<.0002 and min(v[9:])>=0,
                        "poids ou UV invalides")
                blended+=max(v[9:])<.999
        stamp=hashlib.sha256(data+geo+contacts).hexdigest()[:12]
        result.update(ok=True, sign=stamp, note=f"{n} os, {clips} actions, {faces} triangles, {m} appuis",
                      joints=bones, cloth=any(b.startswith("cape") for b in bones), blended=blended)
    except (OSError, ValueError, KeyError, struct.error) as exc:
        result["note"]=f"incomplet ({exc.__class__.__name__})" if isinstance(exc,OSError) else f"incomplet ({exc})"
    return result


def traces(takes=None):
    if takes is None:
        _, takes = MotionEvidence.selected()
    rows = {}
    perf = {}
    scans = set()
    logs = ((log,kind) for folder,kind in takes if kind not in ("coop","carnage")
            for log in sorted(folder.glob("*.log")))
    for log,kind in logs:
        lines=log.read_text(encoding="utf-8-sig")
        if not re.search(r"^(DONE .*|BATCH end=\d+ )failed=0",lines,re.M) or "PASS Motion fixtures rendered" not in lines:
            continue
        scene,_,path=log.stem.rpartition("-")
        if scene=="Batch":
            if kind=="full":
                scans.add(log.parent)
            continue
        key="profile" if "-Profile-" in log.parent.name else "game"
        if "-Batch-" in log.parent.name:
            key="batch"
        if "PASS Motion load" in lines:
            items = dict(re.findall(r"PERF metric=(\S+) n=([^\r\n]+)",lines))
            # Keep pairs from a single run, without mixing passes from
            # different builds, resolutions or adapters.
            machine = re.search(r"^MACHINE gpu=(.+) viewport=(\d+x\d+) peakMiB=(\d+)",lines,re.M)
            adapter,viewport,peak=machine.groups() if machine else ("?","?","—")
            perf[log.parent.name,scene,path]=(log,items,adapter,viewport,peak)
            continue
        trace=log.with_suffix(".csv")
        if not trace.exists() or path!="Current":
            continue
        with trace.open(encoding="utf-8-sig") as f:
            take=list(csv.DictReader(f))
        signals={(int(e["id"]),int(e["actor"])>>32) for e in take if e["kind"]=="model"}
        if kind=="combat":
            key="timeline"
        elif "combat=1" in lines:
            # A profile or low-quality capture must not replace the main
            # camera just because its folder is newer.
            key="combat_profile" if key=="profile" else "combat"
            if " quality=0 " in lines:
                key+="_low"
        elif kind=="actions" and key=="batch":
            key="actions"
        rows[scene,key]=(log,signals,lines)
        ab = log.parent / f"{scene}-AB.mp4"
        if ab.is_file():
            rows[scene,key+"_ab"]=(ab,signals,lines)
    return rows,perf,scans


def applied(row, traces_by_scene):
    # A companion also draws its owner. A bench where the hero fought a
    # skeleton must not receive credit for validating a summoned skeleton.
    group=1 if row.key.startswith("H") else 2 if row.key in ("Legion","Echo") else 4 if row.key=="F20" else 3
    ambient={"Rook":6,"Toad":7,"Crow":7,"Wings":8,"Moth":9,"Wisp":10}
    group=ambient.get(row.key,group)
    idx=CODES.index(row.model)
    refs=[]
    seen=False
    for key,tag in (("game","banc"),("profile","profil"),("combat","combat"),
                    ("combat_profile","combat de profil"),("combat_low","combat Q0"),
                    ("combat_profile_low","profil Q0"),("actions","gestes"),
                    ("timeline","contacts"),("batch","série")):
        scene=row.scene
        if not scene and row.key in ambient:
            # Ambient models are drawn incidentally. A CSV proves a submitted
            # pose, not that the bird was visible in the camera frustum.
            scene=next((case for (case,view),(_,signals,_) in traces_by_scene.items()
                        if view==key and (idx,group) in signals),"")
        entry=traces_by_scene.get((scene,key))
        if entry is None:
            continue
        file,signals,text=entry
        actual=(idx,group) in signals
        seen |= actual
        refs.append(link(tag if actual else tag+" sans preuve de pose",file))
        refs.append(link("CSV",file.with_suffix(".csv")))
        if file.with_suffix(".mp4").is_file():
            refs.append(link("prise",file.with_suffix(".mp4")))
        if file.with_suffix(".jpg").is_file():
            refs.append(link("planche",file.with_suffix(".jpg")))
        if (scene,key+"_ab") in traces_by_scene:
            refs.append(link("A/B",traces_by_scene[scene,key+"_ab"][0]))
    return seen, refs


def verify_batch(folder):
    """Require each use in this exact batch, even when another run has a perfect trace."""
    folder=folder.resolve()
    with (folder/"Captures-Current.csv").open(encoding="utf-8-sig") as stream:
        captures=list(csv.DictReader(stream))
    cases={}
    for shot in captures:
        cases.setdefault(shot["case"],[]).append(int(shot["shot"]))
    inventory=list(roster())
    expected={r.scene for r in inventory}|{"Wall","Entrance"}
    require(set(cases)==expected, "série incomplète ou cas inconnu")
    trace={}
    for name,shots in cases.items():
        require(shots==list(range(12)), f"captures absentes ou répétées pour {name}")
        log=folder/(name+"-Current.log")
        body=log.read_text(encoding="utf-8-sig")
        require("PASS Motion trace integrity" in body and "overflow=0 invalid=0" in body and
                "failed=0" in body and "FAIL " not in body and log.with_suffix(".jpg").is_file(), name)
        with log.with_suffix(".csv").open(encoding="utf-8-sig") as stream:
            actors={(int(e["id"]),int(e["actor"])>>32) for e in csv.DictReader(stream) if e["kind"]=="model"}
        trace[name,"batch"]=log,actors,body
    missing=[r.key for r in inventory if not applied(r,trace)[0]]
    require(not missing, f"modèles non soumis dans cette série {missing}")
    require((8,1) in trace["Wall","batch"][1] and (34,3) in trace["Entrance","batch"][1],
            "personnage absent au mur ou à l’entrée du boss")
    print(f"{len(cases)} scènes, {len(captures)} images, {len(inventory)} usages présentés au moteur")


def batch_reviews(scans):
    rows=[]
    for folder in sorted(scans):
        rows.append(link(folder.name,folder))
        for report in sorted(folder.glob("Captures-*.csv")):
            with report.open(encoding="utf-8-sig") as stream:
                shots=list(csv.DictReader(stream))
            issues=[f"{s['case']} image {s['shot']} ({s['issue']})" for s in shots if s["issue"]]
            note=", ".join(issues) or "aucune alerte technique"
            rows.append(f"{link(report.stem,report)} · {len(shots)} relevés · {note}")
    return " · ".join(rows) or "Série en attente."


def combat_rows(bench):
    """Keep authoritative ticks visible. An impact is not necessarily the latest shot."""
    header=["### Chronologie du combat", "",
        "Le banc Combat suit les pas de simulation et les sources admises par le mixeur. "
        "Les trois valeurs d’une action comptent les départs, les gestes et les sons observés au même pas. "
        "Le mixeur peut limiter les sons rapprochés. Le premier impact peut provenir de toute source. "
        "Les annonces sont les fronts de préparation des adversaires et excluent les simples accélérations. "
        "Ces horloges ne mesurent ni la sortie des haut-parleurs ni les images effectivement perçues.",
        "",
        "| Cas | Départ · geste · son de tir | Activation · geste · son de pouvoir | Maj | Premier tir | Premier impact | Première annonce | Première libération adverse | Premier dégât subi |",
        "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    rows=[]
    for (scene,view),(log,_,_) in sorted(bench.items()):
        if view!="timeline":
            continue
        hero=int(scene[1:])
        for path in ("Legacy","Current"):
            file=log.with_name(f"{scene}-{path}.csv")
            if not file.is_file() or not file.with_suffix(".log").is_file():
                continue
            evidence=file.with_suffix(".log").read_text(encoding="utf-8-sig")
            if "PASS Motion combat events" not in evidence or not re.search(r"^(DONE .*|BATCH end=\d+ )failed=0",evidence,re.M):
                continue
            with file.open(encoding="utf-8-sig") as stream:
                events=[(r["kind"],int(r["id"]),int(r["tick"])) for r in csv.DictReader(stream)]

            def ticks(kind,*codes):
                return {t for k,i,t in events if k==kind and i in codes}

            def action(fx,gesture,voice):
                steps=ticks("fx",fx)
                return f"{len(steps)} · {len(steps & ticks('gesture',gesture))} · {len(steps & ticks('voice',voice))}"

            times=[ticks("fx",0),ticks("fx",1,3),ticks("warning",1,3),ticks("gesture",4),ticks("fx",4)]
            cells=[link(f"{scene} {path}",file),action(0,1,89+hero),action(6,2,98+hero),
                   str(len(ticks("gesture",3))),*(str(min(t,default="—")) for t in times)]
            rows.append("| "+" | ".join(cells)+" |")
    return header+(rows or ["| En attente |"+" — |"*8])


def register():
    catalog=json.loads((ROOT/"Art/CreatureCatalog.json").read_text(encoding="utf8"))
    require(not set(catalog)-set(CODES), "nouveau modèle à ajouter au registre")
    inventory=list(roster())
    require({r.model for r in inventory}==set(CODES) and len(set(r.key for r in inventory))==len(inventory),
            "modèle oublié ou identifiant en double")
    status=json.loads(BOOK.read_text(encoding="utf8")) if BOOK.exists() else {}
    require(not set(status)-{r.key for r in inventory}, "attestation orpheline")
    data={code:inspect(code,catalog) for code in CODES}
    version,takes=MotionEvidence.selected()
    bench,perf,scans=traces(takes)
    raw,entries,observed=[],[],set()
    totals=[[0,0,0,0,0] for _ in CRITERIA]
    by_model=[{} for _ in CRITERIA]
    missing=[]
    for row in inventory:
        d=data[row.model]
        seen,refs=applied(row,bench)
        if seen:
            observed.add(row.model)
            if row.key=="Regent" and ("Entrance","batch") in bench:
                intro=bench["Entrance","batch"][0]
                refs.append(link("entrée",intro.with_suffix(".jpg")))
        ishero=row.model.startswith("hero")
        if ishero:
            report=link("poses",ROOT/f"Art/Heroes/{row.model}.json")
            if report:
                refs.append(report)
        if not seen:
            missing.append(row.key)
        signatures=status.get(row.key,{})
        require(not set(signatures)-set(CRITERIA),f"critère inconnu pour {row.key}")
        cells=[]
        for i,criterion in enumerate(CRITERIA):
            exempt=""
            if criterion=="tissu" and not row.cloth:
                exempt="aucun pan de tissu sur ce corps"
            if criterion=="articulations" and row.key=="Wisp":
                exempt="crâne sans membres"
            if exempt:
                verdict="sans objet, "+exempt
                col=4
            elif criterion in signatures:
                sign=signatures[criterion]
                require(sign["signature"]==d["sign"] and d["ok"] and d["mesh"],
                        f"preuve à reprendre pour {row.key} · {criterion}")
                proof=(ROOT/sign["preuve"]).resolve()
                require(proof.is_relative_to(ROOT) and proof.is_file() and sign["observation"].strip(),
                        f"preuve absente pour {row.key} · {criterion}")
                verdict=link("validé",proof)+" · "+sign["observation"].replace("|","/").replace("\n"," ")
                col=3
            else:
                condition=(criterion!="tissu" or d.get("cloth")) and (criterion!="uv" or
                    all((ROOT/f"Content/Fleet/{name}.uasset").is_file() for name in ("M_Motion","T_MotionPaint")))
                col=2 if seen and d["ok"] and d["mesh"] and condition else int(any(p.exists() for p in d["files"]))
                verdict=("à faire","en cours","intégré à vérifier")[col]
            totals[i][col]+=1
            if col!=4:
                by_model[i][row.model]=min(col,by_model[i].get(row.model,3))
            cells.append(verdict)
        src=link(row.model,SRC/row.source)
        gait=catalog.get(row.model,{}).get("gait","biped" if ishero else "non inventorié")
        morph=GAITS.get(gait,gait)
        if row.key=="F21":morph+=" · trois cous"
        if row.key=="F23":morph+=" · ailes et queue"
        remedy={"float":"animer robe et buste", "fly":"articuler les ailes", "crawl":"séparer cous et appuis",
                "hover":"suspendre le crâne", "trot":"caler les diagonales", "hop":"fléchir avant le bond"}.get(gait,"fléchir et ancrer les pieds")
        if row.key=="F20":remedy="poser le corps de présentation"
        if row.key=="Breed1":remedy="dissocier pinces et quatre pattes"
        if row.key=="F23":remedy="séparer ailes, cou et diagonales"
        info=[f"{row.key} · {row.title}",f"{src} · {morph}",row.usage,row.action,("[R3](../../Art/HeroRigs.md#faucheur-r3) · vérifier la prise et le bas de robe à la sortie de l’esquive" if row.key=="H7" else row.original+" → "+remedy),
              *cells," · ".join(refs) or "validation visuelle en attente"]
        entries.append("| "+" | ".join(info)+" |")
    for code,d in data.items():
        hero=code.startswith("hero")
        source=SCENES[int(code[-1])] if hero else "CreatureRigs.blend"
        refs=[link("Blender",ROOT/"Art"/source),link("export","Art/HeroExport.py" if hero else "Art/CreatureRigs.py")]
        if code=="hero7":refs.extend([link("coupe","Art/ReaperCut.py"),link("surface","Content/Motions/hero7.vr3")])
        if hero:refs.append(link("portrait","Content/Atelier/Reaper.png" if code=="hero7" else f"Content/Atelier/{code}.png"))
        refs.extend(link(label,path) for label,path in zip(("mesh","poses","sol","Unreal"),[*d["files"],d["source"]]))
        raw.append(f"| {code} | {d['note']} | {' · '.join(filter(None,refs))} | {d['sign'] or 'à compléter'} |")
    ready=sum(d["ok"] for d in data.values())
    cooked=sum(d["mesh"] for d in data.values())
    rows=[
        f"# Sillage · Registre des animations de {version}",
        "",
        "[Cahier des charges](../PROMPT_ANIMATIONS_SILLAGE.md) · [Reprise](PROGRESSION.md) · "
        f"[Galerie locale](../../Local/MotionMatrix/{version}/Galerie.html) · [Générateur](../../QA/MotionMatrix.py) · [Décisions de validation](VALIDATIONS.json)",
        "",
        f"Le registre suit **{len(inventory)} usages ou variantes** pour **{len(data)} modèles sources**. "
        f"Les fichiers de {ready} modèles passent la lecture de structure. "
        f"{cooked} maillages Unreal existent sur disque. Nombre de modèles distincts signalés par le banc **{len(observed)}**. "
        "Ces relevés ne jugent ni la silhouette ni la fluidité.",
        "",
        "Les cinq premières colonnes chiffrées comptent les usages. La dernière regroupe les usages par modèle source. "
        "Pour compter un modèle comme validé, chaque usage applicable doit disposer de sa propre attestation.",
        "",
        "| Contrôle | À faire | En cours | Intégré à vérifier | Usages validés / applicables | Sans objet | Modèles validés / concernés |",
        "|---|---:|---:|---:|---:|---:|---:|"]
    for name,counts,models in zip(LABELS,totals,by_model):
        a,b,c,v,x=counts
        done=sum(stage==3 for stage in models.values())
        rows.append(f"| {name} | {a} | {b} | {c} | {v} / {len(inventory)-x} | {x} | {done} / {len(models)} |")
    rows.extend(["",
        "## Règles de lecture", "",
        "Seules les prises liées au même jeu Windows, à ses conteneurs et à la banque de héros retenue sont relues. "
        "Les attestations des autres modèles conservent leur date et leur preuve antérieures. "
        "Une entrée de série compte un usage par corps. Le mur et l’entrée du Régent sont des situations supplémentaires.", "",
        "Un nom de fichier marque au plus un travail en cours. Pour passer à « intégré à vérifier », le banc doit signaler "
        "le bon index de modèle et le bon genre d’acteur après les contrôles de chargement de Draw. "
        "Une capture du chemin de repli ne suffit pas. La trace identifie le modèle soumis au rendu, sans garantir sa visibilité. "
        "Une variante sans séquence dédiée reste en cours, même si son corps de base a été observé.",
        "",
        "Les fonctions d’origine se lisent dans [Flight](../../Source/Sillage/Flight.cpp), "
        "[le bestiaire](../../Source/Sillage/Chronicle.inl), [les formations](../../Source/Sillage/Tactics.inl), "
        "[les variantes](../../Source/Sillage/FenPack.inl) et [les rencontres](../../Source/Sillage/Encounters.inl). "
        "Les marques d’élite constituent des surcouches, pas des squelettes supplémentaires. La ligne de chaque marque identifie "
        "un corps représentatif. Le Champion déchu reprend trois silhouettes selon sa marque. "
        "Les rencontres historiques servent à contrôler l’import et le bestiaire sans ouvrir un acte supplémentaire.",
        "",
        "Pour chaque corps mobile, contrôler aussi le repos, le départ, le freinage, le demi-tour, le déplacement latéral, "
        "l’interruption, la réaction et les transitions d’apparition ou de mort disponibles. "
        "Au camp, vérifier l’armurerie et les gestes d’entraînement. En groupe, contrôler le relevage et la réutilisation des sièges. "
        "Le mannequin de paille fixe reçoit un changement de couleur. Les statues, boucliers posés et effigies de décor "
        "restent immobiles. Lanternes, particules et signes magiques sont des accessoires. Les insignes de classe "
        "font partie des [scènes individuelles](../../Art/HeroSources.py). Comparer les neuf portraits avec et sans équipement, à pose identique.",
        "",
        "## Couverture par usage", "",
        "| Cas | Source et anatomie | Apparition | Geste distinctif | Témoin et correction visée | "+" | ".join(LABELS)+" | Preuves disponibles |",
        "|"+"---|"*12, *entries, "",
        "### Sans signal du modèle attendu dans le banc dédié", "",
        ", ".join(missing) or "Tous les cas ont une trace de soumission.",
        "",
        "## Import par modèle", "",
        "Les contrôles relisent les hiérarchies SKA1, les actions, les influences SKM1 et les marqueurs de semelle. "
        "Les sommets restent en mètres avant la conversion Unreal. La signature abrégée porte sur les trois exports. "
        "Elle ne couvre ni le code du rendu ni les observations humaines.",
        "",
        "[Catalogue](../../Art/CreatureCatalog.json) · [Export](../../Art/MotionExport.py) · "
        "[Semelles](../../Art/MotionContacts.py) · [Peinture](../../Art/PaintMotion.py) · "
        "[Matériau](../../Source/Sillage/MotionBake.inl) · [Animation et appuis](../../Source/Sillage/MotionSkin.cpp)",
        "",
        "Atelier héros · "+" · ".join(filter(None,[link("méthode","docs/animations/INTEGRATION.md"),link("contrôle","Art/HeroAudit.py"),
          link("portraits","Art/HeroPortrait.py"),link("comparaison","docs/art/alpha21/README.md")])),
        "",
        "Atelier créatures · "+" · ".join(filter(None,[link("contrôle","Art/CreatureCheck.py"),
          link("rapport",HISTORY/"FauneAudit/validation.json"),link("inventaire",HISTORY/"FauneAudit/Inventaire.csv"),
          link("damier",HISTORY/"FauneAudit/Grid.png"),link("mouvement",HISTORY/"FauneAudit/Prototypes.mp4")])),
        "",
        "Un atlas partagé de 512 × 512 pixels en BGRA8 représente 1 Mio avant compression et niveaux de détail. "
        "La palette dynamique 192 × 384 en quatre flottants représente 1,125 Mio de données brutes. "
        "Ces tailles ne mesurent pas la mémoire vidéo résidente.",
        "",
        "| Source | Contenu lu | Fichiers | Signature |","|---|---|---|---|", *raw,
        "",
        "## Mesures du banc", "",
        "Le témoin des pivots utilise le même exécutable avec -LegacyMotion. Les cas synthétiques déplacent une silhouette à "
        "60 Hz pendant six secondes. Le profil suit le sujet. La vue Game conserve la caméra du jeu. "
        "Le mode Combat utilise step() avec deux cibles durables. Seule une prise vocale ou sonore admise par le mixeur produit "
        "une entrée voice. Les colonnes de dérive comparent deux images consécutives en appui. Les écarts verticaux sont relatifs "
        "au plan du sol z = 0, pas aux irrégularités cosmétiques du décor. Une paire absente ne vaut jamais zéro.",
        "",
        "Les mesures de sol identifient les groupes 1 (héros), 2 (invocations) et 3 (hostiles). "
        "Le seuil historique de Steps ne concerne que le sous-ensemble d’appuis de son propre trajet.",
        "",
        "Le mode Batch exécute les 79 cas en série dans une même instance. Chaque planche échantillonne 12 images "
        "aux pas 12, 35, 62, 96, 115, 132, 146, 183, 217, 236, 277 et 304. Les colonnes impaires suivent la caméra du jeu, "
        "les paires montrent le profil ou suivent la petite faune de près. Le bestiaire garde sa vue de présentation. La planche sert à repérer les écarts avant de revoir le mouvement en vidéo. "
        "L’analyse de luminance sur la planche signale les aplats et les répétitions consécutives. "
        "Elle ne juge ni les poses ni la visibilité du sujet. "+batch_reviews(scans),
        "",
        "| Cas et caméra | Groupe | Paires | Dérive max. mm/s | Sous le sol mm | Flottement mm | Rapport |",
        "|---|---:|---:|---:|---:|---:|---|"])
    for (scene,view),(log,_,_) in sorted(bench.items()):
        if view.endswith("_ab"):
            continue
        for name,file in (("témoin",log.with_name(scene+"-Legacy.log")),("courant",log)):
            if not file.is_file():
                continue
            lines=file.read_text(encoding="utf-8-sig")
            if not re.search(r"^(DONE .*|BATCH end=\d+ )failed=0",lines,re.M):
                continue
            measurements=re.findall(r"SOLE group=(\d+) phase=(\w+) support=\d+ pairs=(\d+) slip_mm_s=([-\d.]+) below_mm=([-\d.]+) above_mm=([-\d.]+)",lines)
            for group in sorted(set(m[0] for m in measurements)):
                pairs=[m for m in measurements if m[0]==group]
                n=sum(int(m[2]) for m in pairs)
                slip=f"{max(float(m[3]) for m in pairs):.4f}" if n else "—"
                low,high=(max(abs(float(m[k])) for m in pairs) for k in (4,5))
                rows.append(f"| {scene} · {view} · {name} | {group} | {n} | {slip} | {low:.4f} | {high:.4f} | {link('log',file)} |")
    rows.extend(["", *combat_rows(bench), "", "### Coût sans capture", "",
        "Duel suit un héros contre une cible. Court place quatre héros et vingt invocations devant 43 adversaires. "
        "Pool remplit les 180 emplacements d’ennemis. Ces compositions sollicitent le rendu sans simuler quatre clients "
        "ni reproduire une fréquence d’apparition naturelle. Les temps de threads peuvent se chevaucher. Les valeurs sont "
        "les médianes et 95es centiles des images terminées après 60 images d’échauffement. "
        "Le maximum de mémoire couvre toute la durée du processus. Un tiret signale une mesure indisponible. "
        "Comparer uniquement les passages d’une même série sur la même machine et à la même résolution.",
        "",
        "| Série | Cas | Vue | GPU et résolution | Image ms | Préparation scène ms | Jeu ms | Rendu ms | RHI ms | GPU ms | Dessins | Mémoire du processus Mio | Pic Mio |",
        "|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"])
    for (batch,label,mode),(file,items,adapter,viewport,peak) in sorted(perf.items()):
        cells=[]
        for metric in ("wall_ms","stage_ms","game_ms","render_ms","rhi_ms","gpu_ms","draw_calls","working_set_MiB"):
            match=re.match(r"\d+ p50=([\d.]+) p95=([\d.]+)",items.get(metric,""))
            cells.append(" / ".join(f"{float(v):.2f}" for v in match.groups()) if match else "—")
        rows.append(f"| {batch} | {link(label,file)} | {mode} | {adapter} · {viewport} | "+" | ".join(cells)+f" | {peak} |")
    if not perf:
        rows.append("| Mesures en attente |"+" — |"*12)
    rows.extend(["", "### Comparaisons réseau locales", "",
        "Relancer QA/Coop.ps1 avec -Mode 2 puis -Mode 4, -Render et -MotionTrace, avec et sans -SimLag. "
        "Les événements de présence rétablissent la base de comparaison à la reconnexion. "
        "Les écarts hôte et invité portent sur le même siège, le même geste et le même numéro dans les deux chronologies.",
        "",
        " · ".join(link(folder.name,folder/"Rapport.md") for folder,kind in takes if kind=="coop") or "Rapports réseau en attente.",
        "",
        "## Reprise et vérification", "",
        "1. Relire le registre de [progression](PROGRESSION.md), les [régressions](../../Connaissances/Regressions.md) et le cahier. "
        "Vérifier le profil isolé, la version de l’exécutable, les sources et le moteur.",
        "2. Lancer [Motion.ps1](../../QA/Motion.ps1) avec -Mode First -Capture puis -Mode Sample -Case H8 -View Profile -Capture. "
        "Remplacer H8 par le cas voulu. Refaire avec -Mode Combat -Case H0,H8, -Mode Batch puis -Mode Perf. "
        "Le mode All conserve les prises individuelles complètes pour les reprises longues. "
        "Le délai maximal de Batch se règle par -BatchTimeoutSeconds, fixé à 1 200 secondes par défaut. "
        "Après dépassement, vérifier que le processus signalé est terminé avant de réutiliser le banc ActReel. "
        "Utiliser -Root suivi du dossier Windows extrait. Le paramètre -Editor sert aux études intermédiaires. "
        "Les vidéos en temps réel montrent les pivots à gauche et le chemin courant à droite.",
        "3. Vérifier ensuite les deux groupes de joueurs, la reconnexion, les changements d’état et la latence simulée. "
        "Ne pas assimiler une scène de mesure à un test réseau ou un essai en ligne.",
        "4. Après visionnage et vérifications, ajouter dans VALIDATIONS.json une entrée pour la clé du cas et l’un des critères "
        "os, articulations, poids, actions, tissu ou uv. Dans chaque objet, enregistrer signature (colonne de l’export), "
        "preuve (chemin de rapport relatif à la racine) et observation (geste, contexte et constat). "
        "Pour retenir les prises de la livraison, exécuter python -B QA/MotionEvidence.py $windows --select. "
        "Lancer python -B QA/MotionMatrix.py puis python -B QA/MotionMatrix.py --check. "
        "Revoir les attestations à chaque modification du rendu. Les journaux, profils et captures restent en local.",
        "",
        "Témoins locaux de l’alpha.15 · "+" · ".join(filter(None,[
            link("Steps",HISTORY/"Before/Reel-Steps.mp4"),link("mesure Steps",HISTORY/"Before/Steps.log"),
            link("Watch",HISTORY/"Before/Reel-Watch.mp4"),link("mesure Watch",HISTORY/"Before/Watch.log"),
            link("atelier héros",HISTORY/"HeroAudit"),link("atelier faune",HISTORY/"FauneAudit")]))])
    return "\n".join(rows)+"\n"


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--check",action="store_true")
    parser.add_argument("--batch",type=Path,help="Contrôler seulement les poses de ce dossier de captures")
    args=parser.parse_args()
    if args.batch:
        verify_batch(args.batch)
        raise SystemExit(0)
    dest=DOC/"MATRICE.md"
    text=register()
    if args.check:
        require(dest.read_text(encoding="utf8")==text, "registre périmé")
    else:
        DOC.mkdir(parents=True,exist_ok=True)
        dest.write_text(text,encoding="utf8",newline="\n")
    print(text.splitlines()[4])
