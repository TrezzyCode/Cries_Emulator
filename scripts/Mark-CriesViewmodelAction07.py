"""Journal observed actions only; byte offsets are approximate, not exact frame IDs."""
from pathlib import Path
import datetime,json,sys
root=Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-07')
assert len(sys.argv)==2 and len(sys.argv[1])<200
entry={'utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),
       'observation':sys.argv[1],
       'traceBytes':sum(p.stat().st_size for p in root.glob('*.trace')),
       'offsetCaution':'Writer buffering means this is not an exact GL call/frame boundary.'}
with (root/'observations.jsonl').open('a',encoding='utf-8') as stream:
    stream.write(json.dumps(entry,ensure_ascii=False)+'\n')
print(json.dumps(entry,ensure_ascii=False))


