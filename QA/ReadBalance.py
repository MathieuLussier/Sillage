"""Summarize paired trials. Usage: python QA/ReadBalance.py Local/before-full.log Local/after-full.log"""
import csv,sys,statistics as st
from pathlib import Path
def read(name):
    with open(name, encoding="utf-8-sig") as src:
        values=[{k:float(v) for k,v in row.items()} for row in csv.DictReader(line for line in src if ',' in line)]
    assert len(values) in (648,792),len(values)
    return values
def key(r):
    return tuple(int(r[k]) for k in ('wave','cards','players','style','idle'))
def report(files):
    source=list(map(read,files))
    keys=sorted(set(map(key,source[0])))
    assert all(sorted(map(key,rows))==sorted(map(key,source[0])) for rows in source)
    out=csv.writer(sys.stdout,lineterminator='\n')
    out.writerow('wave cards players style idle version n clear_pct dead_pct seconds_if_cleared incoming blocked unblocked healing damage_3s casts'.split())
    for group in keys:
        for file,rows in zip(files,source):
            subset=[r for r in rows if key(r)==group]
            assert len(subset)==12 and len({(r['seed'],r['hero']) for r in subset})==12
            avg=lambda k,scale=1: round(st.mean(r[k]*scale for r in subset),2)
            t=[r['seconds'] for r in subset if r['clear']]
            wave,cards,players,style,idle=group
            out.writerow([wave,cards,players,['weapon','powers','mixed'][style],idle,Path(file).stem.split('-')[0],
                          len(subset),avg('clear',100),avg('dead',100),round(st.mean(t),3) if t else '',
                          avg('incoming'),avg('blocked'),round(avg('incoming')-avg('blocked'),2),avg('healed'),avg('burst'),avg('casts')])
if __name__=='__main__':
    report(sys.argv[1:])
