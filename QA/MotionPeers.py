"""Compare display-side observations. The two simulation clocks are NOT wall clocks."""
import argparse
from collections import Counter
import csv
from pathlib import Path
import re


def read(folder, peer):
    with (folder/f"Peer{peer}.csv").open(encoding="utf-8-sig") as f:
        events = list(csv.DictReader(f))
    log=(folder/f"Peer{peer}.log").read_text(encoding="utf-8-sig")
    if not re.search(r"^MOTION trace=\d+ overflow=0 invalid=0 ", log, re.M):
        raise ValueError(f"Peer {peer} · trace incomplète ou invalide")
    # A drop/rejoin can leave the local observer offline for many ticks.
    # join establishes baselines. Only later count edges require a new gesture.
    visible={}
    count=set()
    duplicates=Counter()
    gestures=Counter()
    counters={}
    masks=[]
    skipped=0
    for event in events:
        kind=event["kind"]
        code=int(event["id"])
        if kind=="roster":
            masks.append(code)
            continue
        if kind not in ("count","join","gesture"):
            continue
        actor=int(event["actor"])
        if actor>>32!=1 or not 1<=code<=3:
            continue
        seat=actor&0xffffffff
        sequence=int(float(event["value"]))
        key=(seat,code,sequence)
        if kind=="join":
            counters[seat,code]=sequence
        elif kind=="count":
            last=counters.get((seat,code),sequence)
            if sequence>last:
                skipped+=sequence-last-1
                count.add(key)
            counters[seat,code]=sequence
        else:
            gestures[code]+=1
            if not sequence:
                continue
            if key in visible:
                duplicates[key]+=1
            else:
                visible[key]=int(event["tick"])
    return dict(visible=visible, expected=count, duplicates=sum(duplicates.values()), gestures=gestures, masks=masks,
                gaps=skipped, drop=bool(re.search("^DROP",log,re.M)), models=sum(e["kind"]=="model" for e in events))


def report(folder, size):
    results=[read(folder,i) for i in range(1,size+1)]
    host=results[0]["visible"]
    out=["# Chronologie locale des gestes", "", folder.name, "",
         "Chaque ligne correspond à une instance distincte. Les numéros de siège commencent à zéro dans la trace. "
         "Le masque de présence est une suite de valeurs binaires. Le bit faible correspond à l’hôte. "
         "Une reprise établit une base, sans transformer les actions de la période absente en nouvelles attaques.",
         "", "| Pair | Présences | Départ volontaire | Tirs | Pouvoirs | Maj | Gestes numérotés | Observés deux fois | Changements sans geste | Geste sans changement | Sauts de compteur |",
         "|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    comparisons=[]
    for peer,r in enumerate(results,1):
        seq=r["visible"]
        masks=" → ".join(format(x,f"0{size}b") for x in r["masks"]) or "—"
        s=r["gestures"]
        diff=len(r["expected"]-seq.keys())
        extra=len(seq.keys()-r["expected"])
        follow=f"{len(seq)} | {r['duplicates']} | {diff} | {extra} | {r['gaps']}" if r["masks"] else "— | — | — | — | —"
        out.append(f"| [P{peer}](Peer{peer}.csv) | {masks} | {'oui' if r['drop'] else 'non'} | {s[1]} | {s[2]} | {s[3]} | {follow} |")
        if peer==1:
            continue
        for seat in range(size):
            ticks=sorted(abs(seq[k]-host[k]) for k in host.keys()&seq.keys() if k[0]==seat)
            if not ticks:
                continue
            n=len(ticks)
            comparisons.append(f"| P{peer} | {seat} | {n} | {ticks[n//2]} | {ticks[n*95//100]} | {ticks[-1]} |")
    out.extend(["", "## Gestes vus des deux côtés", "",
                "L’appariement utilise le siège, le geste et son numéro. Les écarts absolus sont exprimés en pas "
                "de simulation de 1/60 s entre les deux vues au moment de l’affichage. La pose locale prédite, "
                "les instantanés espacés et la file d’interpolation influencent ces valeurs. Elles ne mesurent "
                "ni le temps réseau ni le délai physique de l’écran. Les actions hors présence commune sont exclues.",
                "", "| Invité | Siège | Paires | Médiane | P95 | Maximum |", "|---|---:|---:|---:|---:|---:|"])
    out.extend(comparisons or ["| Aucune paire numérotée | — | — | — | — | — |"])
    out.extend(["","Les écarts, répétitions ou sauts de compteur sont des pistes à examiner, sans attribution automatique "
                "à un bogue ou à la perte réseau. Les fichiers restent locaux. Aucune conclusion sur deux réseaux Internet.",
                "", " · ".join(f"[Journal P{i}](Peer{i}.log)" for i in range(1,size+1))])
    (folder/"Rapport.md").write_text("\n".join(out)+"\n",encoding="utf-8")
    print(f"Motion peers {size}, comparison rows {len(comparisons)}, report {folder/'Rapport.md'}")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("folder",type=Path)
    parser.add_argument("--size",type=int,choices=(2,3,4),required=True)
    args=parser.parse_args()
    report(args.folder,args.size)
