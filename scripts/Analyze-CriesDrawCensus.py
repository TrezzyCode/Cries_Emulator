"""Summarize completed PRIVATE regular-draw census; never creates a filter."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re

def analyze(path):
    if path.is_symlink() or path.stat().st_size > 128*1024*1024:
        raise ValueError('Unexpected audit stream')
    latest=None
    with path.open(encoding='utf-8-sig') as stream:
        for number,line in enumerate(stream,1):
            if number>250000 or len(line)>2*1024*1024:raise ValueError('Audit budget exceeded')
            row=json.loads(line)
            data=row.get('census')
            if row.get('kind')==11 and isinstance(data,dict):latest=data
    if latest is None or latest.get('schema')!=1 or latest.get('status') not in (2,3):
        raise ValueError('Latest census has not completed normally or by explicit cancel')
    start,end=latest['started'],latest['ended']
    if not 0<end-start<=15000 or latest['saturated']:
        raise ValueError('Invalid/saturated census')
    rows=latest['entries']
    if not isinstance(rows,list) or len(rows)>128:raise ValueError('Entry budget exceeded')
    families=defaultdict(lambda:{'draws':0,'submitted':0,'nonpositive':0,'programInstances':0})
    for row in rows:
        if any(not isinstance(row.get(k),str) or not re.fullmatch('[0-9a-f]{64}',row[k]) for k in ('vertex','fragment')):
            raise ValueError('Invalid source digest')
        if any(type(row.get(k)) is not int or row[k]<0 for k in ('draws','submitted','nonpositive','role','mode')) or type(row.get('indexed')) is not bool or row['nonpositive']>row['draws']:
            raise ValueError('Invalid count or primitive metadata')
        # Keep vertex-count and index-count streams and primitive modes separate.
        key=(row['vertex'],row['fragment'],row['role'],row['mode'],row['indexed'])
        entry=families[key]
        for name in ('draws','submitted','nonpositive'):entry[name]+=row[name]
        entry['programInstances']+=1
    if sum(r['draws'] for r in rows)+latest['unattributed']+latest['overflow']!=latest['total']:
        raise ValueError('Incomplete aggregate accounting')
    duration=(end-start)/1000
    ranked=[dict(vertex=k[0],fragment=k[1],role=k[2],mode=k[3],indexed=k[4],**v,
                 drawsPerSecond=v['draws']/duration,filterPermitted=False) for k,v in families.items()]
    ranked.sort(key=lambda r:r['draws'],reverse=True)
    return dict(schema=1,durationSeconds=duration,status=latest['status'],deadline=latest.get('deadline'),started=start,ended=end,totalObserved=latest['total'],
                unattributed=latest['unattributed'],overflow=latest['overflow'],families=ranked,
                scope='Observed regular draw frequency only; not texture frequency, overdraw, GPU cost or FPS savings',
                filteringEnabled=False)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('events',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    if a.output.exists():p.error('Preserve prior report; choose a fresh output')
    result=analyze(a.events);a.output.parent.mkdir(parents=True,exist_ok=True)
    with a.output.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps(dict(durationSeconds=result['durationSeconds'],totalObserved=result['totalObserved'],families=len(result['families']),unattributed=result['unattributed'],overflow=result['overflow'],filteringEnabled=False)))
