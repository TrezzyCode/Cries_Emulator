"""Reconstruct previously observed MatrixVP values before draws, offline only."""
from pathlib import Path
import heapq,json,re,sys
from collections import Counter
from viewmodel_research.identity import Identity
from viewmodel_research.trace_model import Event,feed
from viewmodel_research.camera import Uniforms,RenderState,perspective_features,compare,prefix_evidence
from viewmodel_research.streams import events

def main():
    root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(r'D:\Cries.prj\inspect\renderer-feasibility\capture-20261203\host-09')
    windows=json.loads((root/'selected-frame-ranges.json').read_text())
    roles=json.loads((root/'role-fingerprints.json').read_text())['roles']
    paths=[root/p for p in ['identity-lifecycle.txt','compile-lifecycle.txt','link-status.txt','additional-identity-events.txt','uniform-locations.txt','uniform-events.txt','selected-frames.txt']]
    if (root/'render-state-history.txt').exists():paths.append(root/'render-state-history.txt')
    model=Identity();uniforms=Uniforms(model);render=RenderState(model)
    window=0;states={};rows=[];total=0
    for e in events(paths):
        total+=1;feed(model,e);uniforms.observe(e);render.observe(e)
        while window<len(windows) and e.call>windows[window]['end']:
            window+=1;states={}
        if window==len(windows):break
        if e.call<windows[window]['start']:continue
        c=model.context(e.thread)
        if not c:continue
        s=states.setdefault(c.serial,{'scene':None,'reset':None,'color':None,'depth':None,'write':None})
        if e.name=='glColorMask':s['color']=tuple(e.arg(p)=='GL_TRUE' for p in ('red','green','blue','alpha'))
        elif e.name=='glDepthFunc':s['depth']=e.arg('func')
        elif e.name=='glDepthMask':s['write']=e.arg('flag')=='GL_TRUE'
        elif e.name=='glClear':s['reset']=None
        elif e.name in ('glDrawElements','glDrawArrays'):
            resolved=model.resolve(e.thread)
            role=roles.get(resolved[1].fingerprint) if resolved else None
            snap=uniforms.snapshot(e.thread)
            state=render.snapshot(e.thread)
            if role=='reset' and s['color']==(False,False,False,False) and s['depth']=='GL_ALWAYS' and s['write'] and state and state['depthTest']:
                s['reset']=e.call
            elif role in ('weapon','arms'):
                scene=s['scene']
                record={'frame':windows[window]['end'],'draw':e.call,'role':role,'contextSerial':c.serial,
                        'matrixKnownBeforeDraw':snap is not None,'resetBeforeDraw':s['reset'],
                        'sceneDrawBeforeReset':scene['draw'] if scene else None,'liveTransformAllowed':False}
                if snap:record['matrixSnapshot']=snap
                if scene and snap:
                    record['comparison']=compare(scene['snapshot']['columns'],snap['columns'])
                    record['sceneSnapshot']=scene['snapshot']
                    record['renderState']=state
                    record['prefixEvidence']=prefix_evidence(record['comparison'],scene['state'],state,scene['draw'],s['reset'],e.call)
                rows.append(record)
            elif role is None and snap and perspective_features(snap['columns']) is not None:
                s['scene']={'draw':e.call,'snapshot':snap,'state':state}
        if total%200000==0:print('processed_events',total,flush=True)
    comparable=[r for r in rows if r.get('comparison',{}).get('comparablePerspective')]
    result={'scope':'Previously captured data reconstructed in call order; no future HUD used and no live permission.',
            'eventsProcessed':total,'candidateDraws':len(rows),'matrixKnownBeforeDraw':sum(r['matrixKnownBeforeDraw'] for r in rows),
            'comparisons':len(comparable),'identityIssues':model.issues,'byRole':dict(Counter(r['role'] for r in rows)),
            'rows':rows,'liveTransformAllowed':False}
    result['cameraAndStatePrefixSupported']=sum(row.get('prefixEvidence',{}).get('cameraAndStatePrefixSupported',False) for row in rows)
    if comparable:
        result['comparisonRanges']={key:[min(r['comparison'][key] for r in comparable),max(r['comparison'][key] for r in comparable)] for key in ['matrixMaxDifference','focalRatioX','focalRatioY','basisMaxDifference','cameraCenterDistance']}
    (root/'camera-prefix-evidence.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    print(json.dumps({k:v for k,v in result.items() if k!='rows'},indent=2))

if __name__=='__main__':main()
