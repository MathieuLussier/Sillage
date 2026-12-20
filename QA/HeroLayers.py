"""Mesurer la suite des gestes initialement couverts, à partir de -InputProof.
Les poids ne constituent pas une mesure de la visibilité depuis la caméra.
"""
import argparse
import csv
from collections import Counter
from io import StringIO
from pathlib import Path
from statistics import median
import re

import OmegaReplay

KINDS = ('Arme','Pouvoir','Technique','Esquive')
LEADS = {3:'Arme',4:'Pouvoir',5:'Technique',7:'Esquive',8:'Impact',11:'Carnage'}


def read(text, hero, ticks, timing):
    results = [[] for _ in range(4)]
    seen = set()
    for line in text.splitlines():
        if not line.startswith('RECOVERY'):
            continue
        m = re.fullmatch(r'RECOVERY action=([0-3]) step=(\d+) lead=(\d+) steps=(\d+) '
                         r'return=(-?\d+) peak=([\de.+\-]+) cut=([01])',line)
        if not m:
            raise ValueError(line)
        kind, step, lead, n, delay = map(int, m.groups()[:5])
        weight, cut = float(m[6]), int(m[7])
        if (not 1<=step<=ticks or not 1<=n<=ticks+1-step or (kind,step) in seen
                or lead not in LEADS or (lead==11 and hero!=5) or lead==(3,4,5,7)[kind]
                or (kind==1 and lead==11) or not 0<=weight<=1
                or not (delay==-1 if weight==0 else 1<=delay<n)):
            raise ValueError(line)
        results[kind].append((step,lead,n,delay,weight,cut))
        seen.add((kind,step))
    if tuple(map(len,results))!=tuple(timing[8:12]):
        raise ValueError(f'H{hero} · masques incomplets, {list(map(len,results))}, {timing}')
    return results


def weights(text, records, timing):
    # Keep the all-start histogram separate from the subset initially
    # hidden by another layer. A tiny nonzero return is not a strong pose.
    result=[None]*4
    for line in text.splitlines():
        if not line.startswith('WEIGHT'):
            continue
        m=re.fullmatch(r'WEIGHT action=([0-3]) zero=(\d+) below10=(\d+) below25=(\d+) '
                       r'below50=(\d+) majority=(\d+)',line)
        if not m:
            raise ValueError(line)
        index=int(m[1])
        bins=tuple(map(int,m.groups()[1:]))
        if result[index] is not None or sum(bins)!=int(timing[index]):
            raise ValueError(line)
        masked=Counter(4 if w>=.5 else 3 if w>=.25 else 2 if w>=.1 else int(w>0)
                       for _,_,_,_,w,_ in records[index])
        if masked[0]!=bins[0] or any(masked[b]>value for b,value in enumerate(bins)):
            raise ValueError(line)
        result[index]=bins
    if None in result:
        raise ValueError('Répartition des poids incomplète')
    return result


def stats(items):
    delays = [d for _,_,_,d,_,_ in items if d>0]
    lost = sum(d<0 and not c for _,_,_,d,_,c in items)
    cut = sum(d<0 and c for _,_,_,d,_,c in items)
    assert len(delays)+lost+cut==len(items)
    return (len(items),len(delays),lost,cut,sum(w>=.25 for _,_,_,_,w,_ in items),
            median(delays) if delays else '',max(delays,default=''))


def report(root, indices):
    buf = StringIO()
    writer = csv.writer(buf,delimiter='\t',lineterminator='\n')
    writer.writerow('Essai Héros Ligne Graine Geste Départs Couverts Retour Absents Interrompus Quart Médiane Maximum PicNul Sous10 De10À25 De25À50 AuMoins50 DominanteAuDépart'.split())
    totals = [[] for _ in KINDS]
    starts = Counter()
    aggregate = [Counter() for _ in KINDS]
    # Earlier pilot recordings expose the masked subset only. They are
    # useful for diagnosis, never for the complete release table.
    require_bands = len(indices)==54
    measured = 0
    for index in indices:
        row = OmegaReplay.check(index,root,True)
        timing = OmegaReplay.receipt(index,root,row)[4:]
        text = (root/f'{index:02d}/Saved/BancEssai/InputProof/run.log').read_text(encoding='utf-8-sig')
        records = read(text,index//6,int(row[4]),timing)
        if require_bands or 'WEIGHT ' in text:
            bands = weights(text, records, timing)
            measured += 1
        else:
            bands = [()] * 4
        for k, items in enumerate(records):
            aggregate[k].update(dict(enumerate(bands[k])))
            counts = Counter(LEADS[e[1]] for e in items)
            labels = ', '.join(f'{name} {n}' for name,n in sorted(counts.items()))
            writer.writerow([*row[:4],KINDS[k],timing[k],*stats(items),*bands[k],labels])
            totals[k].extend(items)
            starts[k]+=timing[k]
    for k,items in enumerate(totals):
        masked,back,lost,cut,quarter,typical,worst = stats(items)
        print(f'{KINDS[k]} · {masked}/{starts[k]} couverts au départ, {back} retours '
              f'({quarter} à 25 % ou plus), {lost} absents, {cut} interrompus, '
              f'médiane et maximum des retours en pas {typical or "—"} / {worst or "—"}')
        if measured==len(indices):
            print('   Pics à 0, ]0,10[, [10,25[, [25,50[, [50,100] % ·',*[aggregate[k][b] for b in range(5)])
    if measured!=len(indices):
        print('Enregistrements partiels · pas de distribution globale des poids')
    return buf.getvalue()


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path)
    cli.add_argument('--indices',nargs='+',type=int,choices=range(54))
    out = cli.add_mutually_exclusive_group()
    out.add_argument('--tsv',type=Path)
    out.add_argument('--check',type=Path)
    args = cli.parse_args()
    if args.indices and (args.tsv or args.check):
        cli.error('Les tableaux complets exigent les 54 essais.')
    data = report(args.root,args.indices or range(54))
    if args.tsv:
        args.tsv.write_text(data,encoding='utf-8',newline='')
    elif args.check and args.check.read_text(encoding='utf-8')!=data:
        raise SystemExit('Mesures des gestes différentes')
