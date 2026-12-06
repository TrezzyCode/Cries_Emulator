"""Bounded-memory event merging. Small fragments can contain completion-order records."""
import heapq,re
from .trace_model import Event

def stream(path,verify_sorted=True):
    current=None;body=[];previous=-1
    with path.open(encoding='utf-8-sig') as source:
        for line in source:
            m=re.match(r'^(\d+) @([0-9a-fA-F]+) (\w+)\(',line)
            if m:
                if current:
                    event=Event(*current,''.join(body).strip())
                    if verify_sorted and event.call<previous:raise ValueError('Unsorted trace input '+str(path))
                    previous=event.call;yield event
                current=(int(m[1]),int(m[2],16),m[3]);body=[line]
            elif current:body.append(line)
        if current:
            event=Event(*current,''.join(body).strip())
            if verify_sorted and event.call<previous:raise ValueError('Unsorted final event')
            yield event

def events(paths,small_limit=8_000_000):
    # Never load hundreds of MB of uniform history into a list. Large unsorted
    # inputs stop the audit and need explicit preprocessing, rather than a guess.
    sources=[iter(sorted(stream(p,False),key=lambda e:e.call)) if p.stat().st_size<=small_limit else stream(p) for p in paths]
    last=None
    for e in heapq.merge(*sources,key=lambda e:e.call):
        if last and e.call==last.call:
            if e!=last:raise ValueError('Conflicting duplicate call '+str(e.call))
            continue
        last=e;yield e
